#pragma once
#include <QNetworkAddressEntry>
#include <QVariantList>

struct Scan {
    QVariantList devices;
    QString error;
};
namespace UsbDetector {
Scan scan(const QString &ethernet = {});
bool isPeer(const QNetworkAddressEntry &local, const QHostAddress &target);
QString sourceFor(const QString &interface, const QString &target);
}
