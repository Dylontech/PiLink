#include "DeviceManager.h"
#include <QtConcurrentRun>
#include <QSocketNotifier>
#include <libudev.h>

DeviceManager::DeviceManager(LinkChoice choice, QObject *parent)
    : QObject(parent), m_choice(std::move(choice))
{
    connect(&m_watcher, &QFutureWatcher<Scan>::finished, this, [this] {
        m_scanning = false;
        if (m_obsolete) {
            m_obsolete = false;
            refresh();
            return;
        }
        const auto result = m_watcher.result();
        if (!m_ready || result != m_scan) {
            m_ready = true;
            m_scan = result;
            emit changed();
        }
        emit scanningChanged();
    });
    m_context = udev_new();
    if (m_context)
        m_monitor = udev_monitor_new_from_netlink(m_context, "udev");
    if (m_monitor && udev_monitor_filter_add_match_subsystem_devtype(m_monitor, "net", nullptr) == 0
        && udev_monitor_enable_receiving(m_monitor) == 0) {
        auto *notifier = new QSocketNotifier(udev_monitor_get_fd(m_monitor), QSocketNotifier::Read, this);
        connect(notifier, &QSocketNotifier::activated, this, [this] {
            while (auto *event = udev_monitor_receive_device(m_monitor))
                udev_device_unref(event);
            refresh();
        });
    }
    connect(&m_timer, &QTimer::timeout, this, &DeviceManager::refresh);
    m_timer.start(3000);
    refresh();
}

DeviceManager::~DeviceManager()
{
    if (m_monitor)
        udev_monitor_unref(m_monitor);
    if (m_context)
        udev_unref(m_context);
}

void DeviceManager::select(LinkChoice choice)
{
    m_choice = std::move(choice);
    m_scan = {};
    m_ready = false;
    // A pending scan belongs to the previous cable. Never publish its candidates.
    m_obsolete = scanning();
    emit changed();
    refresh();
}

void DeviceManager::refresh()
{
    if (scanning())
        return;
    m_scanning = true;
    m_watcher.setFuture(QtConcurrent::run(UsbDetector::scan, m_choice));
    emit scanningChanged();
}
