#pragma once
#include "devices/DeviceManager.h"
#include "vnc/DisplayBuffer.h"
#include <semaphore>
#include <thread>

class ConnectionManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(State state READ state NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)
    Q_PROPERTY(QString fingerprint READ fingerprint NOTIFY changed)
    Q_PROPERTY(QString target READ target NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(DisplayBuffer *display READ display CONSTANT)
public:
    enum State {
        Disconnected, DeviceDetected, NetworkInitializing, Authenticating,
        HostVerificationRequired, InspectingRemoteSystem, SetupRequired, Installing,
        StartingSession, ConnectingDisplay, Connected, Reconnecting, Error, Disconnecting,
        TestComplete
    };
    Q_ENUM(State)
    explicit ConnectionManager(DeviceManager &devices);
    ~ConnectionManager() override;
    State state() const { return m_state; }
    QString message() const { return m_message; }
    QString fingerprint() const { return m_fingerprint; }
    QString target() const { return m_target; }
    bool busy() const { return m_busy; }
    DisplayBuffer *display() { return &m_display; }
    Q_INVOKABLE void chooseUsb();
    Q_INVOKABLE void chooseEthernet(const QString &port);
    Q_INVOKABLE void changeConnection();
    Q_INVOKABLE void start(const QString &interface, const QString &ip, const QString &user,
                           const QString &password, bool desktop, bool startWayVnc = false);
    Q_INVOKABLE void acceptHost();
    Q_INVOKABLE void cancel();
signals:
    void changed();
private:
    void updateDevices();
    void set(State state, QString message = {});
    void post(State state, const QString &message, const QString &fingerprint = {});
    void finish(State state, const QString &message);
    DeviceManager &m_devices;
    DisplayBuffer m_display;
    State m_state = Disconnected;
    QString m_message, m_fingerprint, m_target, m_interface, m_source;
    bool m_busy = false;
    std::binary_semaphore m_accept{0};
    std::jthread m_worker;
};
