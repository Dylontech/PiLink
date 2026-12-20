#include "SSHManager.h"
#include "Inspect.h"
#include <QDeadlineTimer>
#include <QDir>
#include <QMap>
#include <QObject>
#include <netdb.h>
#include <poll.h>
#include <unistd.h>

namespace {
void require(bool condition, const QString &message)
{
    if (!condition)
        throw SessionError{message};
}

auto numericAddress(const QString &address, unsigned port)
{
    addrinfo hints{};
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_NUMERICHOST | AI_NUMERICSERV;
    addrinfo *result = nullptr;
    require(getaddrinfo(address.toUtf8().constData(), QByteArray::number(port).constData(), &hints, &result) == 0,
            QObject::tr("Dirección IP o ámbito de enlace no válido."));
    return std::unique_ptr<addrinfo, decltype(&freeaddrinfo)>(result, freeaddrinfo);
}

QString fingerprint(ssh_session session)
{
    ssh_key key = nullptr;
    require(ssh_get_server_publickey(session, &key) == SSH_OK, QObject::tr("El servidor no entregó su clave."));
    unsigned char *hash = nullptr;
    size_t size = 0;
    const int rc = ssh_get_publickey_hash(key, SSH_PUBLICKEY_HASH_SHA256, &hash, &size);
    ssh_key_free(key);
    require(rc == SSH_OK, QObject::tr("No se pudo calcular la huella."));
    const auto encoded = QByteArray(reinterpret_cast<char *>(hash), int(size)).toBase64(QByteArray::OmitTrailingEquals);
    ssh_clean_pubkey_hash(&hash);
    return "SHA256:" + QString::fromLatin1(encoded);
}
}

SSHManager::SSHManager(std::stop_token stop) : m_stop(stop), m_session(ssh_new())
{
    require(m_session, QObject::tr("No se pudo iniciar LibSSH."));
}

SSHManager::~SSHManager()
{
    if (m_display) {
        ssh_channel_send_eof(m_display.get());
        ssh_blocking_flush(m_session, 150);
        m_display.reset();
    }
    ssh_disconnect(m_session);
    ssh_free(m_session);
    // SSH_OPTIONS_FD keeps ownership with the caller.
    if (m_fd >= 0)
        close(m_fd);
}

void SSHManager::waitNetwork(int timeout)
{
    pollfd fd{m_fd, POLLIN, 0};
    if (ssh_get_poll_flags(m_session) & SSH_WRITE_PENDING)
        fd.events |= POLLOUT;
    const int result = poll(&fd, 1, timeout);
    require((result >= 0 || errno == EINTR) && !(fd.revents & (POLLERR | POLLNVAL)),
            QObject::tr("Se perdió la conexión SSH."));
}

int SSHManager::retry(const std::function<int()> &operation, int again)
{
    QDeadlineTimer deadline(10000);
    while (!m_stop.stop_requested()) {
        const int rc = operation();
        if (rc != again)
            return rc;
        require(!deadline.hasExpired(), QObject::tr("Tiempo de espera SSH agotado."));
        waitNetwork(80);
    }
    throw SessionError{QObject::tr("Conexión cancelada.")};
}

void SSHManager::connectTo(const Endpoint &e, const std::function<bool(const QString &)> &trust)
{
    const auto local = numericAddress(e.source, 0);
    const auto remote = numericAddress(e.host, e.port);
    m_fd = socket(local->ai_family, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    const auto device = e.interface.toUtf8();
    require(m_fd >= 0 && !device.isEmpty()
            && local->ai_family == remote->ai_family
            && setsockopt(m_fd, SOL_SOCKET, SO_BINDTODEVICE, device.constData(), device.size()+1) == 0
            && bind(m_fd, local->ai_addr, local->ai_addrlen) == 0,
            QObject::tr("No se pudo limitar la conexión a la interfaz seleccionada."));
    int rc = ::connect(m_fd, remote->ai_addr, remote->ai_addrlen);
    if (rc < 0 && errno == EINPROGRESS) {
        QDeadlineTimer deadline(6000);
        pollfd fd{m_fd, POLLOUT, 0};
        while (!deadline.hasExpired() && !m_stop.stop_requested()) {
            if (poll(&fd, 1, 80) <= 0)
                continue;
            int error = 0;
            socklen_t size = sizeof(error);
            if (getsockopt(m_fd, SOL_SOCKET, SO_ERROR, &error, &size) == 0 && error == 0)
                rc = 0;
            break;
        }
    }
    require(rc == 0, QObject::tr("SSH no responde. Comprueba la IP, el cable y que SSH esté habilitado."));
    auto option = [this](ssh_options_e name, const void *value) {
        require(ssh_options_set(m_session, name, value) == SSH_OK, QObject::tr("Opción SSH no admitida."));
    };
    const bool noConfig = false;
    option(SSH_OPTIONS_PROCESS_CONFIG, &noConfig);
    option(SSH_OPTIONS_HOST, e.host.toUtf8().constData());
    option(SSH_OPTIONS_USER, e.user.toUtf8().constData());
    option(SSH_OPTIONS_PORT, &e.port);
    option(SSH_OPTIONS_FD, &m_fd);
    if (!e.knownHosts.isEmpty())
        option(SSH_OPTIONS_KNOWNHOSTS, e.knownHosts.toUtf8().constData());
    ssh_set_blocking(m_session, 0);
    require(retry([&]{ return ssh_connect(m_session); }) == SSH_OK,
            QObject::tr("Falló la negociación SSH. Comprueba el servidor."));
    const auto digest = fingerprint(m_session);
    switch (ssh_session_is_known_server(m_session)) {
    case SSH_KNOWN_HOSTS_OK:
        break;
    case SSH_KNOWN_HOSTS_UNKNOWN:
    case SSH_KNOWN_HOSTS_NOT_FOUND:
        require(trust(digest) && !m_stop.stop_requested(), QObject::tr("Huella no autorizada."));
        require(ssh_session_update_known_hosts(m_session) == SSH_OK,
                QObject::tr("No se pudo guardar la clave pública en known_hosts."));
        break;
    case SSH_KNOWN_HOSTS_CHANGED:
    case SSH_KNOWN_HOSTS_OTHER:
        throw SessionError{QObject::tr("¡Cambió la identidad SSH! Conexión bloqueada. Verifica la huella fuera de PiLink: %1").arg(digest)};
    default:
        throw SessionError{QObject::tr("No se pudo verificar known_hosts.")};
    }
}

void SSHManager::authenticate(const QByteArray &password)
{
    const int rc = retry([&] {
        return password.isEmpty() ? ssh_userauth_agent(m_session, nullptr)
                                  : ssh_userauth_password(m_session, nullptr, password.constData());
    }, SSH_AUTH_AGAIN);
    require(rc == SSH_AUTH_SUCCESS, password.isEmpty()
            ? QObject::tr("Clave rechazada. Comprueba las claves cargadas en ssh-agent.")
            : QObject::tr("Autenticación rechazada. Revisa el usuario y la contraseña."));
}

Inspection SSHManager::inspect()
{
    Channel channel(ssh_channel_new(m_session), ssh_channel_free);
    require(channel && retry([&]{ return ssh_channel_open_session(channel.get()); }) == SSH_OK
            && retry([&]{ return ssh_channel_request_exec(channel.get(), inspection); }) == SSH_OK,
            QObject::tr("No fue posible ejecutar la inspección por SSH."));
    QByteArray output;
    QDeadlineTimer deadline(12000);
    for (;;) {
        require(!deadline.hasExpired() && !m_stop.stop_requested(), QObject::tr("Inspección interrumpida o agotada."));
        char buffer[2048];
        int n = ssh_channel_read_nonblocking(channel.get(), buffer, sizeof(buffer), 0);
        require(n >= 0 || n == SSH_AGAIN || n == SSH_EOF, QObject::tr("Error de lectura SSH."));
        if (n > 0) {
            output.append(buffer, n);
            require(output.size() <= 16384, QObject::tr("Respuesta de inspección demasiado grande."));
        } else if (ssh_channel_is_eof(channel.get()) || n == SSH_EOF) {
            break;
        } else {
            waitNetwork(80);
        }
    }
    return Inspection::parse(output);
}

void SSHManager::startWayVnc()
{
    m_display.reset(ssh_channel_new(m_session));
    const auto channel = m_display.get();
    const auto error = QObject::tr("No se pudo iniciar WayVNC en la salida activa. Comprueba el puerto 5900 y la sesión Wayland.");
    require(channel && retry([&]{ return ssh_channel_open_session(channel); }) == SSH_OK
            && retry([&]{ return ssh_channel_request_exec(channel, startDisplay); }) == SSH_OK, error);
    QDeadlineTimer deadline(12000);
    QByteArray reply;
    while (!reply.contains('\n')) {
        require(!m_stop.stop_requested() && !deadline.hasExpired() && reply.size() < 64, error);
        char buffer[64];
        const int n = ssh_channel_read_nonblocking(channel, buffer, sizeof(buffer), 0);
        if (n > 0)
            reply.append(buffer, n);
        else {
            require((n == 0 || n == SSH_AGAIN) && !ssh_channel_is_eof(channel), error);
            waitNetwork(80);
        }
    }
    require(reply == "ready\n", error);
    m_renew.setRemainingTime(5000);
}

bool SSHManager::keepDisplayAlive()
{
    if (!m_display)
        return true;
    if (ssh_channel_is_eof(m_display.get()) || ssh_channel_is_closed(m_display.get()))
        return false;
    if (!m_renew.hasExpired())
        return true;
    const int n = ssh_channel_write(m_display.get(), "\n", 1);
    if (n == 1)
        m_renew.setRemainingTime(5000);
    return n == 1 || n == SSH_AGAIN || n == 0;
}

Channel SSHManager::forward(unsigned port)
{
    Channel channel(ssh_channel_new(m_session), ssh_channel_free);
    require(channel && retry([&] {
        return ssh_channel_open_forward(channel.get(), "127.0.0.1", int(port), "127.0.0.1", 0);
    }) == SSH_OK, QObject::tr("No se pudo abrir el túnel. Revisa WayVNC y AllowTcpForwarding."));
    return channel;
}

Inspection Inspection::parse(const QByteArray &data)
{
    QMap<QString, QString> values;
    for (const auto &line : data.split('\n')) {
        const int pos = line.indexOf('=');
        if (pos > 0)
            values[line.left(pos)] = QString::fromUtf8(line.mid(pos+1)).simplified().left(100);
    }
    QStringList fields{values["model"], values["os"], values["arch"]};
    fields.removeAll("");
    return {fields.join(" · "), values["status"]};
}

QString Inspection::description() const
{
    if (ready()) return QObject::tr("Sesión Wayland y puerto VNC local disponibles.");
    if (status == "root") return QObject::tr("Usa el usuario del escritorio, no root.");
    if (status == "no-wayvnc") return QObject::tr("Falta WayVNC. En Lite también se necesita un escritorio Wayland.");
    if (status == "no-wlr-randr") return QObject::tr("Falta wlr-randr para comprobar las salidas gráficas.");
    if (status == "no-ss") return QObject::tr("No se pudo verificar el puerto con ss (iproute2).");
    if (status == "no-session") return QObject::tr("No hay una sesión Wayland detectable para este usuario. Comprueba el inicio gráfico.");
    if (status == "no-output") return QObject::tr("No se pudo verificar una salida activa. Configura la resolución sin monitor.");
    if (status == "public") return QObject::tr("VNC está expuesto fuera del loopback. Limítalo a 127.0.0.1.");
    if (status == "no-listener") return QObject::tr("Hay una salida activa. Marca «Iniciar WayVNC» y pulsa «Abrir escritorio» para compartirla sin monitor.");
    return QObject::tr("Inspección incompleta. Comprueba Bash y las herramientas del sistema remoto.");
}
