#include "NetworkManagerAdapter.h"
#include <QDBusConnection>
#include <QDBusReply>
#include <QFile>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>

namespace {
const QString service = "org.freedesktop.NetworkManager";
QDBusMessage call(const QString &path, const QString &api, const QString &method,
                  const QVariantList &args)
{
    auto msg = QDBusMessage::createMethodCall(service, path, api, method);
    msg.setArguments(args);
    msg.setAutoStartService(false);
    return QDBusConnection::systemBus().call(msg, QDBus::Block, 500);
}

}

QString NetworkManagerAdapter::gateway(const QString &interface)
{
    QDBusReply<QDBusObjectPath> device = call("/org/freedesktop/NetworkManager", service,
                                             "GetDeviceByIpIface", {interface});
    if (!device.isValid())
        return {};
    const QString properties = "org.freedesktop.DBus.Properties";
    QDBusReply<QDBusVariant> config = call(device.value().path(), properties, "Get",
                                           {service + ".Device", "Ip4Config"});
    const auto path = config.value().variant().value<QDBusObjectPath>().path();
    if (path.isEmpty() || path == "/")
        return {};
    QDBusReply<QDBusVariant> ip = call(path, properties, "Get", {service + ".IP4Config", "Gateway"});
    return ip.value().variant().toString();
}

QMap<QString, QString> NetworkManagerAdapter::usbNeighbors(const QString &interface)
{
    QMap<QString, QString> ips;
    QFile arp("/proc/net/arp");
    if (arp.open(QIODevice::ReadOnly)) {
        for (auto line : arp.readAll().split('\n')) {
            const auto parts = line.simplified().split(' ');
            if (parts.size() == 6 && parts[5] == interface.toUtf8() && parts[2] == "0x2")
                ips.insert(QString::fromLatin1(parts[0]), QString::fromLatin1(parts[3]));
        }
    }
    return ips;
}

QMap<QString, QString> NetworkManagerAdapter::linkNeighbors(const QString &interface)
{
    // Read the kernel cache only; never send probes or assume the gateway is the Pi.
    QProcess ip;
    ip.start("/usr/bin/ip", {"-j", "neigh", "show", "dev", interface});
    if (!ip.waitForFinished(600)) {
        ip.kill();
        ip.waitForFinished();
        return {};
    }
    QMap<QString, QString> peers;
    const auto entries = QJsonDocument::fromJson(ip.readAllStandardOutput()).array();
    for (const auto &entry : entries) {
        const auto row = entry.toObject();
        const auto state = row["state"].toArray();
        if (row["lladdr"].toString().isEmpty() || state.contains("FAILED") || state.contains("INCOMPLETE"))
            continue;
        QHostAddress address(row["dst"].toString());
        if (address.protocol() == QHostAddress::IPv6Protocol && address.isLinkLocal())
            address.setScopeId(interface);
        if (!address.isNull())
            peers.insert(address.toString(), row["lladdr"].toString());
    }
    return peers;
}
