#pragma once
#include "UsbDetector.h"
#include <QObject>
#include <QFutureWatcher>
#include <QTimer>

class DeviceManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList devices READ devices NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(bool ready READ ready NOTIFY changed)
    Q_PROPERTY(bool scanning READ scanning NOTIFY scanningChanged)
    Q_PROPERTY(QString ethernet READ ethernet CONSTANT)
public:
    explicit DeviceManager(QString ethernet = {}, QObject *parent = nullptr);
    QString ethernet() const { return m_ethernet; }
    ~DeviceManager() override;
    QVariantList devices() const { return m_scan.devices; }
    QString error() const { return m_scan.error; }
    bool ready() const { return m_ready; }
    bool scanning() const { return m_watcher.isRunning(); }
    Q_INVOKABLE void refresh();
signals:
    void changed();
    void scanningChanged();
private:
    const QString m_ethernet;
    Scan m_scan;
    QTimer m_timer;
    QFutureWatcher<Scan> m_watcher;
    bool m_ready = false;
    struct udev *m_context = nullptr;
    struct udev_monitor *m_monitor = nullptr;
};
