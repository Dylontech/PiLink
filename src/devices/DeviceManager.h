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
    Q_PROPERTY(bool choosing READ choosing NOTIFY changed)
    Q_PROPERTY(QString ethernet READ ethernet NOTIFY changed)
    Q_PROPERTY(QStringList ethernetPorts READ ethernetPorts NOTIFY changed)
    Q_PROPERTY(int usbCount READ usbCount NOTIFY changed)
public:
    explicit DeviceManager(LinkChoice choice = {}, QObject *parent = nullptr);
    bool choosing() const { return m_choice.mode == LinkChoice::Choose; }
    QString ethernet() const { return m_choice.port; }
    QStringList ethernetPorts() const { return m_scan.ethernetPorts; }
    int usbCount() const { return m_scan.usbCount; }
    void select(LinkChoice choice);
    ~DeviceManager() override;
    QVariantList devices() const { return m_scan.devices; }
    QString error() const { return m_scan.error; }
    bool ready() const { return m_ready; }
    bool scanning() const { return m_scanning; }
    Q_INVOKABLE void refresh();
signals:
    void changed();
    void scanningChanged();
private:
    LinkChoice m_choice;
    Scan m_scan;
    QTimer m_timer;
    QFutureWatcher<Scan> m_watcher;
    bool m_ready = false;
    bool m_scanning = false;
    bool m_obsolete = false;
    struct udev *m_context = nullptr;
    struct udev_monitor *m_monitor = nullptr;
};
