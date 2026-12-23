#include "UsbDetector.h"
#include "network/LinkDiscovery.h"
#include "network/NetworkManagerAdapter.h"
#include <QDir>
#include <QFile>
#include <QNetworkInterface>
#include <algorithm>
#include <libudev.h>
#include <memory>
#include <utility>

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

UsbDetector::Peers UsbDetector::selectPeers(const QList<QNetworkAddressEntry> &locals,
                                           const QMap<QString, QString> &neighbors)
{
    Peers peers;
    for (auto it = neighbors.cbegin(); it != neighbors.cend(); ++it) {
        const auto &ip = it.key();
        const QHostAddress address(ip);
        if (std::ranges::any_of(locals, [&](const auto &entry) { return entry.ip() == address; }))
            continue;
        if (std::ranges::any_of(locals, [&](const auto &entry) { return isPeer(entry, address); }))
            peers.addresses << ip;
    }
    if (peers.addresses.size() == 1) {
        peers.suggestion = peers.addresses.first();
    } else if (peers.addresses.size() == 2) {
        // Dual-stack on one board is not a choice between two devices.
        const auto &first = peers.addresses.first();
        const auto &last = peers.addresses.last();
        if (!neighbors.value(first).isEmpty() && neighbors.value(first) == neighbors.value(last)
            && QHostAddress(first).protocol() != QHostAddress(last).protocol())
            peers.suggestion = QHostAddress(first).protocol() == QHostAddress::IPv4Protocol ? first : last;
    }
    return peers;
}

namespace {
bool hasTransmitErrors(const QString &interface)
{
    QFile errors("/sys/class/net/" + interface + "/statistics/tx_errors");
    return errors.open(QIODevice::ReadOnly) && errors.readLine().trimmed().toULongLong() > 0;
}

UsbDetector::Peers discover(const QString &name, const QList<QNetworkAddressEntry> &locals,
                            bool direct, bool allowMulticast)
{
    using UsbDetector::selectPeers;
    QHostAddress ipv4, ipv6;
    for (const auto &entry : locals) {
        if (entry.ip().protocol() == QHostAddress::IPv4Protocol)
            ipv4 = entry.ip();
        else
            ipv6 = entry.ip();
    }
    QMap<QString, QString> neighbors;
    if (!direct && !ipv4.isNull())
        neighbors = NetworkManagerAdapter::usbNeighbors(name);
    if (direct || !ipv6.isNull())
        neighbors.insert(NetworkManagerAdapter::linkNeighbors(name));
    auto peers = selectPeers(locals, neighbors);
    if (!direct && !ipv4.isNull() && peers.addresses.isEmpty())
        peers = selectPeers(locals, {{NetworkManagerAdapter::gateway(name), {}}});

    if (allowMulticast && peers.addresses.isEmpty()) {
        QMap<QString, QString> replies;
        if (!ipv4.isNull()) {
            for (const auto &ip : LinkDiscovery::findPi(name, ipv4))
                replies.insert(ip, {});
            peers = selectPeers(locals, replies);
        }
        if (peers.addresses.isEmpty() && !ipv6.isNull()) {
            for (const auto &ip : LinkDiscovery::echoNeighbors(name, ipv6))
                replies.insert(ip, {});
            peers = selectPeers(locals, replies);
        }
    }
    if (!direct && peers.addresses.isEmpty())
        peers = selectPeers(locals, {{"10.12.194.1", {}}});
    return peers;
}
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
    struct Port {
        QNetworkInterface nic;
        QString product;
        bool likelyPi;
        bool gadget;
    };
    QList<Port> ports;
    udev_list_entry *item;
    udev_list_entry_foreach(item, udev_enumerate_get_list_entry(list.get())) {
        std::unique_ptr<udev_device, decltype(&udev_device_unref)> dev(
            udev_device_new_from_syspath(context.get(), udev_list_entry_get_name(item)), udev_device_unref);
        if (!dev)
            continue;
        const QString name = QString::fromUtf8(udev_device_get_sysname(dev.get()));
        auto *usb = udev_device_get_parent_with_subsystem_devtype(dev.get(), "usb", "usb_device");
        if (!udev_device_get_parent(dev.get()) || (direct && (usb || name != choice.port))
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
        const bool gadget = usb && QByteArray(udev_device_get_sysattr_value(usb, "idVendor")) == "2e8a"
            && QByteArray(udev_device_get_sysattr_value(usb, "idProduct")) == "0013";
        const bool likelyPi = gadget || (product + vendor).contains("raspberry", Qt::CaseInsensitive);
        ports << Port{nic, product.left(64), likelyPi, gadget};
    }
    for (const auto &port : std::as_const(ports)) {
        const auto &nic = port.nic;
        const bool allowIpv6 = direct || port.gadget;
        QList<QNetworkAddressEntry> entries;
        QStringList locals;
        for (const auto &entry : nic.addressEntries()) {
            if (entry.ip().protocol() != QHostAddress::IPv4Protocol && !(allowIpv6 && entry.ip().isLinkLocal()))
                continue;
            locals << entry.ip().toString();
            entries << entry;
        }
        const bool running = nic.flags().testFlag(QNetworkInterface::IsRunning);
        // USB mode enumerates all adapters. Never query an unrelated or unselected USB network.
        const bool allowMulticast = direct || (ports.size() == 1 && port.gadget);
        Peers peers;
        if (running && !entries.isEmpty())
            peers = discover(nic.name(), entries, direct, allowMulticast);
        const bool txErrors = running && peers.addresses.isEmpty() && hasTransmitErrors(nic.name());
        result.devices << QVariantMap{{"name", nic.name()}, {"product", port.product},
            {"likelyPi", port.likelyPi}, {"running", running}, {"allowIpv6", allowIpv6},
            {"txErrors", txErrors},
            {"locals", locals}, {"peers", peers.addresses}, {"suggestion", peers.suggestion}};
    }
    result.ethernetPorts.sort();
    if (direct && result.devices.isEmpty())
        result.error = QObject::tr("El puerto Ethernet físico %1 no está disponible.").arg(choice.port);
    return result;
}
