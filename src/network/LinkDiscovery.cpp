#include "LinkDiscovery.h"
#include <QDeadlineTimer>
#include <QNetworkDatagram>
#include <QNetworkInterface>
#include <QRandomGenerator>
#include <QScopeGuard>
#include <QUdpSocket>
#include <QVariant>
#include <QtEndian>
#include <arpa/nameser.h>
#include <arpa/inet.h>
#include <netinet/icmp6.h>
#include <poll.h>
#include <unistd.h>

namespace {
bool bindDevice(int fd, const QString &interface)
{
    const auto name = interface.toUtf8();
    return !name.isEmpty() && setsockopt(fd, SOL_SOCKET, SO_BINDTODEVICE,
                                         name.constData(), name.size() + 1) == 0;
}
}

bool LinkDiscovery::answersPiQuery(const QByteArray &packet, quint16 id, const QHostAddress &sender)
{
    ns_msg message;
    if (sender.protocol() != QHostAddress::IPv4Protocol || packet.size() > 4096
        || ns_initparse(reinterpret_cast<const unsigned char *>(packet.constData()), packet.size(), &message) < 0
        || ns_msg_id(message) != id || !ns_msg_getflag(message, ns_f_qr)
        || ns_msg_getflag(message, ns_f_opcode) || ns_msg_getflag(message, ns_f_rcode)
        || ns_msg_getflag(message, ns_f_tc))
        return false;

    // A legacy unicast answer must advertise the sender itself, not a third host.
    for (int i = 0; i < ns_msg_count(message, ns_s_an); ++i) {
        ns_rr record;
        if (ns_parserr(&message, ns_s_an, i, &record) < 0)
            return false;
        if (ns_rr_type(record) == ns_t_a && (ns_rr_class(record) & 0x7fff) == ns_c_in
            && ns_rr_rdlen(record) == 4 && ns_rr_ttl(record) > 0
            && qstricmp(ns_rr_name(record), "raspberrypi.local") == 0
            && qFromBigEndian<quint32>(ns_rr_rdata(record)) == sender.toIPv4Address())
            return true;
    }
    return false;
}

QStringList LinkDiscovery::findPi(const QString &interface, const QHostAddress &ipv4)
{
    QUdpSocket socket;
    if (ipv4.protocol() != QHostAddress::IPv4Protocol || !socket.bind(ipv4, 0)
        || !bindDevice(socket.socketDescriptor(), interface))
        return {};

    // RFC 6762 §5.1: an ephemeral source port requests a unicast reply.
    QByteArray query = QByteArray::fromHex("000000000001000000000000");
    const quint16 id = QRandomGenerator::global()->bounded(1, 65536);
    qToBigEndian(id, query.data());
    query.append(char(11)).append("raspberrypi").append(char(5)).append("local");
    query += QByteArray::fromHex("0000010001"); // root, A, IN
    socket.setSocketOption(QAbstractSocket::MulticastTtlOption, 255);
    if (socket.writeDatagram(query, QHostAddress("224.0.0.251"), 5353) != query.size())
        return {};

    QStringList replies;
    QDeadlineTimer deadline(350);
    for (int i = 0; i < 32 && !deadline.hasExpired(); ++i) {
        if (!socket.hasPendingDatagrams() && !socket.waitForReadyRead(deadline.remainingTime()))
            break;
        const auto response = socket.receiveDatagram(4097);
        const auto sender = response.senderAddress();
        if (response.senderPort() == 5353 && sender != ipv4 && answersPiQuery(response.data(), id, sender))
            replies << sender.toString();
    }
    return replies;
}

QStringList LinkDiscovery::echoNeighbors(const QString &interface, const QHostAddress &ipv6)
{
    const auto index = QNetworkInterface::interfaceIndexFromName(interface);
    if (index <= 0 || ipv6.protocol() != QHostAddress::IPv6Protocol
        || !ipv6.isLinkLocal() || ipv6.scopeId() != interface)
        return {};

    // Linux ping socket: no raw socket, elevated permissions or external ping.
    const int fd = socket(AF_INET6, SOCK_DGRAM | SOCK_CLOEXEC | SOCK_NONBLOCK, IPPROTO_ICMPV6);
    if (fd < 0)
        return {};
    const auto closeSocket = qScopeGuard([fd] { close(fd); });
    sockaddr_in6 link{};
    link.sin6_family = AF_INET6;
    link.sin6_scope_id = index;
    const auto source = ipv6.toIPv6Address();
    memcpy(&link.sin6_addr, source.c, sizeof(link.sin6_addr));
    if (!bindDevice(fd, interface) || bind(fd, reinterpret_cast<sockaddr *>(&link), sizeof(link)) < 0)
        return {};

    icmp6_hdr request{};
    request.icmp6_type = ICMP6_ECHO_REQUEST;
    request.icmp6_seq = QRandomGenerator::global()->generate() & 0xffff;
    inet_pton(AF_INET6, "ff02::1", &link.sin6_addr);
    if (sendto(fd, &request, sizeof(request), 0, reinterpret_cast<sockaddr *>(&link), sizeof(link)) < 0)
        return {};

    QStringList replies;
    QDeadlineTimer deadline(350);
    pollfd input{fd, POLLIN, 0};
    for (int i = 0; i < 32 && !deadline.hasExpired(); ++i) {
        if (poll(&input, 1, deadline.remainingTime()) <= 0)
            break;
        icmp6_hdr reply{};
        sockaddr_in6 sender{};
        socklen_t size = sizeof(sender);
        if (recvfrom(fd, &reply, sizeof(reply), 0, reinterpret_cast<sockaddr *>(&sender), &size) != sizeof(reply)
            || reply.icmp6_type != ICMP6_ECHO_REPLY || reply.icmp6_code != 0
            || reply.icmp6_seq != request.icmp6_seq || sender.sin6_scope_id != link.sin6_scope_id)
            continue;
        QHostAddress address(sender.sin6_addr.s6_addr);
        address.setScopeId(interface);
        if (address.isLinkLocal() && address != ipv6)
            replies << address.toString();
    }
    return replies;
}
