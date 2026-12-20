#include "ConnectionManager.h"
#include "ssh/SSHTunnelManager.h"
#include "vnc/VNCClient.h"
#include <QRegularExpression>

ConnectionManager::ConnectionManager(DeviceManager &devices) : m_devices(devices)
{
    connect(&devices, &DeviceManager::changed, this, &ConnectionManager::updateDevices);
    updateDevices();
}

ConnectionManager::~ConnectionManager()
{
    m_worker.request_stop();
    if (m_worker.joinable())
        m_worker.join();
}

void ConnectionManager::set(State state, QString message)
{
    m_state = state;
    m_message = std::move(message);
    if (state != HostVerificationRequired)
        m_fingerprint.clear();
    emit changed();
}

void ConnectionManager::chooseUsb()
{
    if (!m_busy && m_devices.choosing())
        m_devices.select({LinkChoice::Usb, {}});
}

void ConnectionManager::chooseEthernet(const QString &port)
{
    if (!m_busy && m_devices.choosing() && !port.isEmpty())
        m_devices.select({LinkChoice::Ethernet, port});
}

void ConnectionManager::changeConnection()
{
    if (!m_busy && !m_devices.choosing()) {
        m_target.clear();
        m_devices.select({});
    }
}

void ConnectionManager::updateDevices()
{
    if (!m_busy) {
        set(m_devices.devices().isEmpty() ? Disconnected : DeviceDetected);
        return;
    }
    for (const auto &item : m_devices.devices()) {
        const auto nic = item.toMap();
        if (nic["name"] == m_interface && nic["running"].toBool()
            && nic["locals"].toStringList().contains(m_source))
            return;
    }
    cancel();
}

void ConnectionManager::post(State state, const QString &message, const QString &fingerprint)
{
    QMetaObject::invokeMethod(this, [this, state, message, fingerprint] {
        if (m_state != Disconnecting) {
            m_fingerprint = fingerprint;
            set(state, message);
        }
    }, Qt::QueuedConnection);
}

void ConnectionManager::finish(State state, const QString &message)
{
    QMetaObject::invokeMethod(this, [this, state, message] {
        m_busy = false;
        m_display.clear();
        if (m_state == Disconnecting)
            updateDevices();
        else
            set(state, message);
    }, Qt::QueuedConnection);
}

void ConnectionManager::cancel()
{
    if (m_busy && m_state != Disconnecting) {
        m_worker.request_stop();
        set(Disconnecting, tr("Cerrando la conexión…"));
    }
}

void ConnectionManager::acceptHost()
{
    if (m_state == HostVerificationRequired) {
        set(Authenticating, tr("Verificando la clave…"));
        m_accept.release();
    }
}

void ConnectionManager::start(const QString &interface, const QString &ip, const QString &user,
                              const QString &password, bool desktop, bool startWayVnc)
{
    if (m_busy)
        return;
    static const QRegularExpression login("^[a-zA-Z_][a-zA-Z0-9._-]{0,63}\\z");
    if (!login.match(user).hasMatch() || user == "root" || password.contains(QChar::Null)) {
        set(Error, tr("Indica un usuario válido del escritorio, distinto de root."));
        return;
    }
    QHostAddress address(ip);
    if (address.protocol() == QHostAddress::IPv6Protocol && address.scopeId().isEmpty())
        address.setScopeId(interface);
    const auto host = address.toString();
    QString source;
    for (const auto &item : m_devices.devices()) {
        const auto nic = item.toMap();
        if (nic["name"] != interface || !nic["running"].toBool())
            continue;
        const auto locals = nic["locals"].toStringList();
        if (!locals.contains(host))
            source = UsbDetector::sourceFor(interface, host);
        if (!locals.contains(source))
            source.clear();
        break;
    }
    if (source.isEmpty() || (address.protocol() == QHostAddress::IPv4Protocol && ip != host)) {
        set(Error, tr("Usa una IP de la Raspberry Pi en el enlace seleccionado, no la del PC."));
        return;
    }
    m_interface = interface;
    m_source = source;
    m_target = user + "@" + host;
    m_busy = true;
    m_accept.try_acquire();
    m_display.clear();
    set(NetworkInitializing, tr("Conectando por %1…").arg(interface));
    const Endpoint endpoint{interface, source, host, user, 22, {}};
    m_worker = std::jthread([this, endpoint, desktop, startWayVnc, secret = password.toUtf8()](std::stop_token stop) mutable {
        try {
            SSHManager ssh(stop);
            ssh.connectTo(endpoint, [&](const QString &hash) {
                post(HostVerificationRequired, tr("Confirma la identidad SSH."), hash);
                QDeadlineTimer deadline(90000);
                while (!deadline.hasExpired() && !stop.stop_requested()) {
                    if (m_accept.try_acquire_for(std::chrono::milliseconds(80)))
                        return true;
                }
                return false;
            });
            post(Authenticating, tr("Autenticando por SSH…"));
            ssh.authenticate(secret);
            secret.fill(0);
            post(InspectingRemoteSystem, tr("SSH autenticado. Comprobando Wayland y WayVNC…"));
            auto info = ssh.inspect();
            if (desktop && startWayVnc && info.status == "no-listener") {
                post(StartingSession, tr("Iniciando WayVNC temporal en la Raspberry Pi…"));
                ssh.startWayVnc();
                info = ssh.inspect();
            }
            const auto message = tr("SSH verificado. %1\n%2").arg(info.system, info.description());
            if (!desktop || !info.ready()) {
                finish(info.ready() ? TestComplete : SetupRequired, message);
                return;
            }
            post(StartingSession, tr("Abriendo el túnel SSH…"));
            SSHTunnelManager::run(ssh, 5900, stop, [&](int fd) {
                post(ConnectingDisplay, tr("Esperando el escritorio de WayVNC…"));
                VNCClient::run(fd, m_display, stop, [&] {
                    post(Connected, info.system);
                });
            });
            finish(Disconnected, {});
        } catch (const SessionError &error) {
            secret.fill(0);
            finish(Error, error.message);
        } catch (const std::exception &) {
            secret.fill(0);
            finish(Error, tr("No se pudo completar la sesión."));
        }
    });
}
