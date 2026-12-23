#pragma once
#include <QHostAddress>
#include <QStringList>

namespace LinkDiscovery {
bool answersPiQuery(const QByteArray &packet, quint16 id, const QHostAddress &sender);
QStringList findPi(const QString &interface, const QHostAddress &ipv4);
QStringList echoNeighbors(const QString &interface, const QHostAddress &ipv6);
}
