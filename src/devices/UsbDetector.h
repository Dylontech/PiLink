#pragma once
#include <QMap>
#include <QNetworkAddressEntry>
#include <QVariantList>

struct LinkChoice {
    enum Mode { Choose, Usb, Ethernet };
    Mode mode = Choose;
    QString port;
};

struct Scan {
    QVariantList devices;
    QString error;
    QStringList ethernetPorts;
    int usbCount = 0;
    bool operator==(const Scan &) const = default;
};
namespace UsbDetector {
struct Peers {
    QStringList addresses;
    QString suggestion;
};
Peers selectPeers(const QList<QNetworkAddressEntry> &locals, const QMap<QString, QString> &neighbors);
Scan scan(const LinkChoice &choice);
bool isPeer(const QNetworkAddressEntry &local, const QHostAddress &target);
QString sourceFor(const QString &interface, const QString &target);
}
