#include "UsbDetector.h"
#include "network/NetworkManagerAdapter.h"
#include <QDir>
#include <QNetworkInterface>
#include <libudev.h>
#include <memory>

bool UsbDetector::isPeer(const QNetworkAddressEntry &local, const QHostAddress &target)
{
    if (local.ip().protocol() == QHostAddress::IPv6Protocol)
        return local.ip().isLinkLocal() && target.protocol() == QHostAddress::IPv6Protocol
            && target.isLinkLocal() && target != local.ip() && !local.ip().scopeId().isEmpty()
            && target.scopeId() == local.ip().scopeId() && local.prefixLength() > 0
            && target.isInSubnet(local.ip(), local.prefixLength());
    if (local.ip().protocol() != QAbstractSocket::IPv4Protocol || local.prefixLength() <= 0
        || target.protocol() != QAbstractSocket::IPv4Protocol || target.isLoopback()
        || target.isMulticast() || target == local.ip() || target == QHostAddress::AnyIPv4
        || target == QHostAddress::Broadcast || !target.isInSubnet(local.ip(), local.prefixLength()))
        return false;
    const auto network = local.ip().toIPv4Address() & local.netmask().toIPv4Address();
    return local.prefixLength() >= 31 || (target.toIPv4Address() != network && target != local.broadcast());
}

QString UsbDetector::sourceFor(const QString &interface, const QString &target)
{
    const auto nic = QNetworkInterface::interfaceFromName(interface);
    if (!nic.flags().testFlag(QNetworkInterface::IsRunning))
        return {};
    for (const auto &entry : nic.addressEntries())
        if (isPeer(entry, QHostAddress(target)))
            return entry.ip().toString();
    return {};
}

Scan UsbDetector::scan(const LinkChoice &choice)
{
    Scan result;
    const bool direct = choice.mode == LinkChoice::Ethernet;
    std::unique_ptr<udev, decltype(&udev_unref)> context(udev_new(), udev_unref);
    if (!context || !QDir("/sys/class/net").exists() || QNetworkInterface::allInterfaces().isEmpty())
        return {{}, QObject::tr("No se puede consultar la red del sistema. Revisa el acceso a sysfs y netlink."), {}};
    std::unique_ptr<udev_enumerate, decltype(&udev_enumerate_unref)> list(
        udev_enumerate_new(context.get()), udev_enumerate_unref);
    if (!list || udev_enumerate_add_match_subsystem(list.get(), "net") < 0
        || udev_enumerate_scan_devices(list.get()) < 0)
        return {{}, QObject::tr("No se pudieron enumerar las interfaces con udev."), {}};
    udev_list_entry *item;
    udev_list_entry_foreach(item, udev_enumerate_get_list_entry(list.get())) {
        std::unique_ptr<udev_device, decltype(&udev_device_unref)> dev(
            udev_device_new_from_syspath(context.get(), udev_list_entry_get_name(item)), udev_device_unref);
        if (!dev)
            continue;
        const QString name = QString::fromUtf8(udev_device_get_sysname(dev.get()));
        auto *usb = udev_device_get_parent_with_subsystem_devtype(dev.get(), "usb", "usb_device");
        if (!udev_device_get_parent(dev.get()) || (direct && name != choice.port)
            || (choice.mode == LinkChoice::Usb && !usb))
            continue;
        const auto nic = QNetworkInterface::interfaceFromName(name);
        if (nic.type() != QNetworkInterface::Ethernet)
            continue;
        // The chooser only needs local hardware, not addresses or neighbor tables.
        if (choice.mode == LinkChoice::Choose) {
            if (usb)
                ++result.usbCount;
            else
                result.ethernetPorts << name;
            continue;
        }
        const QString product = direct ? QObject::tr("Ethernet directo")
                                       : QString::fromUtf8(udev_device_get_sysattr_value(usb, "product")).simplified();
        const QString vendor = direct ? QString() : QString::fromUtf8(udev_device_get_sysattr_value(usb, "manufacturer"));
        QStringList locals, candidates;
        const auto hints = direct ? NetworkManagerAdapter::linkNeighbors(name) : NetworkManagerAdapter::peers(name);
        for (const auto &entry : nic.addressEntries()) {
            if (entry.ip().protocol() != QHostAddress::IPv4Protocol && !(direct && entry.ip().isLinkLocal()))
                continue;
            locals << entry.ip().toString();
            for (const auto &hint : hints)
                if (isPeer(entry, QHostAddress(hint)))
                    candidates << hint;
        }
        candidates.removeDuplicates();
        result.devices << QVariantMap{{"name", name}, {"product", product.left(64)},
            {"likelyPi", (product + vendor).contains("raspberry", Qt::CaseInsensitive)},
            {"running", nic.flags().testFlag(QNetworkInterface::IsRunning)},
            {"locals", locals}, {"peers", candidates}};
    }
    result.ethernetPorts.sort();
    if (direct && result.devices.isEmpty())
        result.error = QObject::tr("El puerto Ethernet físico %1 no está disponible.").arg(choice.port);
    return result;
}
