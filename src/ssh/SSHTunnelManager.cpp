#include "SSHTunnelManager.h"
#include <QDeadlineTimer>
#include <QObject>
#include <poll.h>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>

namespace {
struct Socket {
    int fd;
    ~Socket() { close(fd); }
};

void relay(SSHManager &manager, ssh_channel channel, int fd, std::stop_token stop)
{
    const auto ssh = manager.handle();
    QByteArray upstream, downstream;
    char data[65536];
    QDeadlineTimer grace(QDeadlineTimer::Forever);
    bool closed = false;
    while (ssh_is_connected(ssh) && !ssh_channel_is_closed(channel) && manager.keepDisplayAlive()) {
        if (stop.stop_requested() && grace.isForever())
            grace.setRemainingTime(300); // let RFB send key and button releases
        if (grace.hasExpired())
            break;
        bool moved = false;
        if (!closed && upstream.isEmpty()) {
            const auto n = recv(fd, data, sizeof(data), MSG_DONTWAIT);
            if (n > 0)
                upstream.append(data, n);
            else if (!n || (errno != EAGAIN && errno != EINTR))
                closed = true;
        }
        if (!upstream.isEmpty()) {
            const int n = ssh_channel_write(channel, upstream.constData(), upstream.size());
            if (n < 0 && n != SSH_AGAIN)
                break;
            if (n > 0) {
                upstream.remove(0, n);
                moved = true;
            }
        }
        if (closed && upstream.isEmpty()) {
            ssh_channel_send_eof(channel);
            ssh_blocking_flush(ssh, 150);
            break;
        }
        if (downstream.isEmpty()) {
            const int n = ssh_channel_read_nonblocking(channel, data, sizeof(data), 0);
            if (n > 0)
                downstream.append(data, n);
            else if ((n < 0 && n != SSH_AGAIN) || ssh_channel_is_eof(channel))
                break;
        }
        if (!downstream.isEmpty()) {
            const auto n = send(fd, downstream.constData(), downstream.size(), MSG_DONTWAIT | MSG_NOSIGNAL);
            if (n < 0 && errno != EAGAIN && errno != EINTR)
                break;
            if (n > 0) {
                downstream.remove(0, n);
                moved = true;
            }
        }
        if (!moved) {
            pollfd fds[] = {{fd, 0, 0}, {ssh_get_fd(ssh), POLLIN, 0}};
            if (upstream.isEmpty()) fds[0].events |= POLLIN;
            if (!downstream.isEmpty()) fds[0].events |= POLLOUT;
            if (ssh_get_poll_flags(ssh) & SSH_WRITE_PENDING) fds[1].events |= POLLOUT;
            if (poll(fds, 2, 50) < 0 && errno != EINTR)
                break;
            if (fds[1].revents & (POLLHUP | POLLERR | POLLNVAL))
                break;
        }
    }
}
}

void SSHTunnelManager::run(SSHManager &ssh, unsigned port, std::stop_token stop,
                           const std::function<void(int)> &client)
{
    auto channel = ssh.forward(port);
    int sockets[2];
    if (socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, sockets) < 0)
        throw SessionError{QObject::tr("No se pudo crear el canal VNC privado.")};
    Socket local{sockets[0]};
    std::exception_ptr error;
    std::jthread decoder([&] {
        try { client(sockets[1]); }
        catch (...) { error = std::current_exception(); }
    });
    relay(ssh, channel.get(), local.fd, stop);
    shutdown(local.fd, SHUT_RDWR);
    decoder.join();
    if (error)
        std::rethrow_exception(error);
}
