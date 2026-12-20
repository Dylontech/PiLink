#pragma once
#include <QDeadlineTimer>
#include <QString>
#include <functional>
#include <libssh/libssh.h>
#include <memory>
#include <stop_token>

struct Endpoint {
    QString interface, source, host, user;
    unsigned port = 22;
    QString knownHosts;
};

struct Inspection {
    QString system, status;
    QString description() const;
    bool ready() const { return status == "ready"; }
    static Inspection parse(const QByteArray &data);
};

struct SessionError {
    QString message;
};

using Channel = std::unique_ptr<ssh_channel_struct, decltype(&ssh_channel_free)>;

// All LibSSH calls for a session run on the same worker.
class SSHManager {
public:
    explicit SSHManager(std::stop_token stop);
    ~SSHManager();
    SSHManager(const SSHManager &) = delete;
    SSHManager &operator=(const SSHManager &) = delete;
    void connectTo(const Endpoint &endpoint, const std::function<bool(const QString &)> &trust);
    void authenticate(const QByteArray &password);
    Inspection inspect();
    void startWayVnc();
    bool keepDisplayAlive();
    Channel forward(unsigned port);
    ssh_session handle() const { return m_session; }
private:
    int retry(const std::function<int()> &operation, int again = SSH_AGAIN);
    void waitNetwork(int timeout);
    std::stop_token m_stop;
    ssh_session m_session = nullptr;
    int m_fd = -1;
    Channel m_display{nullptr, ssh_channel_free};
    QDeadlineTimer m_renew;
};
