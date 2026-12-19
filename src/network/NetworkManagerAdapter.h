#pragma once
#include <QStringList>
namespace NetworkManagerAdapter {
QStringList peers(const QString &interface);
QStringList linkNeighbors(const QString &interface);
}
