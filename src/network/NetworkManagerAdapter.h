#pragma once
#include <QMap>
#include <QString>
namespace NetworkManagerAdapter {
QString gateway(const QString &interface);
QMap<QString, QString> usbNeighbors(const QString &interface);
QMap<QString, QString> linkNeighbors(const QString &interface);
}
