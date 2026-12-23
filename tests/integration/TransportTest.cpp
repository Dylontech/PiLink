#include "ssh/SSHManager.h"
#include "network/LinkDiscovery.h"
#include <QtTest>
#include <QNetworkDatagram>
#include <QNetworkInterface>
#include <QUdpSocket>
#include "ssh/SSHTunnelManager.h"
#include "vnc/VNCClient.h"
#include <rfb/rfb.h>
#include <thread>
#include <csignal>
#include <arpa/inet.h>

class TransportTest : public QObject {
    Q_OBJECT
    const QString dir = qEnvironmentVariable("PILINK_TEST_DIR");
    const Endpoint endpoint{"lo", "127.0.0.1", "127.0.0.1", qEnvironmentVariable("PILINK_TEST_USER"),
                            qEnvironmentVariableIntValue("PILINK_TEST_PORT") * 1u, dir + "/known"};
private slots:
    void mdnsLoopback() {
        QUdpSocket listener, responder;
        const QHostAddress group("224.0.0.251");
        const QHostAddress peer("127.0.0.2");
        if (!listener.bind(group, 5353, QUdpSocket::ShareAddress)
            || !responder.bind(peer, 5353, QUdpSocket::ShareAddress))
            QSKIP("mDNS port unavailable on loopback");
        QVERIFY(setsockopt(listener.socketDescriptor(), SOL_SOCKET, SO_BINDTODEVICE, "lo", 3) == 0);
        QVERIFY(listener.joinMulticastGroup(group, QNetworkInterface::interfaceFromName("lo")));

        QStringList found;
        std::jthread client([&] { found = LinkDiscovery::findPi("lo", QHostAddress::LocalHost); });
        QVERIFY(listener.waitForReadyRead(1000));
        const auto request = listener.receiveDatagram();
        QCOMPARE(request.senderAddress(), QHostAddress(QHostAddress::LocalHost));
        QCOMPARE(request.data().mid(2), QByteArray::fromHex(
            "000000010000000000000b7261737062657272797069056c6f63616c0000010001"));
        auto response = request.data();
        response[2] = char(0x84);
        response[7] = 1;
        response += QByteArray::fromHex("c00c000100010000000a00047f000002");
        QCOMPARE(responder.writeDatagram(response, request.senderAddress(), request.senderPort()), response.size());
        client.join();
        QCOMPARE(found, QStringList{peer.toString()});
    }
    void ipv6Loopback() {
        if (!QNetworkInterface::allAddresses().contains(QHostAddress::LocalHostIPv6))
            QSKIP("IPv6 loopback disabled");
        auto e = endpoint;
        e.source = e.host = "::1";
        e.knownHosts = dir + "/known6";
        try {
            SSHManager first({});
            bool asked = false;
            first.connectTo(e, [&](const auto &hash) { asked = true; return hash.startsWith("SHA256:"); });
            QVERIFY(asked);
            SSHManager known({});
            known.connectTo(e, [](const auto &) { return false; });
            known.authenticate({});
        } catch (const SessionError &error) { QFAIL(qPrintable(error.message)); }
    }
    void firstContact() {
        QVERIFY(!dir.isEmpty());
        SSHManager ssh({});
        QString fingerprint;
        try {
            ssh.connectTo(endpoint, [&](const QString &hash) { fingerprint = hash; return false; });
            QFAIL("Unknown key accepted");
        } catch (const SessionError &error) {
            QVERIFY2(fingerprint.startsWith("SHA256:"), qPrintable(error.message));
            QVERIFY(!QFile::exists(endpoint.knownHosts));
        }
    }
    void authorizeAndInspect() {
        SSHManager ssh({});
        bool asked = false;
        try {
            ssh.connectTo(endpoint, [&](const auto &) { asked = true; return true; });
            QVERIFY(asked);
            ssh.authenticate({});
            const auto info = ssh.inspect();
            QVERIFY(!info.system.isEmpty());
            QVERIFY(!info.status.isEmpty());
            qInfo() << info.system << info.status;
        } catch (const SessionError &error) { QFAIL(qPrintable(error.message)); }
    }
    void rejectedPassword() {
        SSHManager ssh({});
        try {
            ssh.connectTo(endpoint, [](const auto &){ return false; });
        } catch (const SessionError &error) { QFAIL(qPrintable(error.message)); }
        QVERIFY_THROWS_EXCEPTION(SessionError, ssh.authenticate("not-a-real-password"));
    }
    void changedKey() {
        auto e = endpoint;
        e.knownHosts = dir + "/changed";
        SSHManager ssh({});
        try {
            ssh.connectTo(e, [](const auto &){ return true; });
            QFAIL("Changed key accepted");
        } catch (const SessionError &error) { QVERIFY2(error.message.contains("identidad"), qPrintable(error.message)); }
    }
    void desktopOverSSH() {
        std::signal(SIGPIPE, SIG_IGN);
        SSHManager ssh({});
        try {
            ssh.connectTo(endpoint, [](const auto &){ return false; });
            ssh.authenticate({});
        } catch (const SessionError &error) { QFAIL(qPrintable(error.message)); }

        const int port = qEnvironmentVariableIntValue("PILINK_VNC_PORT");
        QVERIFY(port > 1024);
        int argc = 1;
        char name[] = "test";
        char *argv[] = {name, nullptr};
        auto *screen = rfbGetScreen(&argc, argv, 160, 120, 8, 3, 4);
        QVERIFY(screen);
        screen->listenInterface = htonl(INADDR_LOOPBACK);
        screen->port = port;
        screen->ipv6port = 0;
        screen->alwaysShared = TRUE;
        screen->desktopName = "PiLink test";
        QByteArray pixels(320*240*4, 0);
        screen->frameBuffer = pixels.data();
        for (int i = 0; i < 320*240; ++i)
            pixels[i*4 + screen->serverFormat.redShift/8] = char(255);
        struct Record { bool key = false, pointer = false, released = false; } record;
        screen->screenData = &record;
        screen->kbdAddEvent = [](rfbBool down, rfbKeySym key, rfbClientPtr client) {
            auto *r = static_cast<Record *>(client->screen->screenData);
            if (key == 0xf1) {
                if (down) r->key = true;
                else r->released = true;
            }
        };
        screen->ptrAddEvent = [](int buttons, int x, int y, rfbClientPtr client) {
            if (buttons == 1 && x == 70 && y == 50)
                static_cast<Record *>(client->screen->screenData)->pointer = true;
        };
        rfbInitServer(screen);
        DisplayBuffer display;
        std::stop_source stop;
        std::atomic_bool gotFrame = false, resized = false;
        connect(&display, &DisplayBuffer::changed, &display, [&] {
            QSize size;
            display.takeDirty(size);
            QImage copy(size, QImage::Format_RGB32);
            QPainter painter(&copy);
            display.draw(painter, copy.rect());
            painter.end();
            if (size == QSize(160,120) && copy.pixelColor(80,60) == QColor(Qt::red) && !gotFrame.exchange(true)) {
                display.send({Input::Key, 0xf1, true});
                display.send({Input::Pointer, 1, false, QPoint(70,50)});
            }
            if (size == QSize(320,240)) {
                resized = true;
                display.send({Input::Release});
            }
        }, Qt::DirectConnection);
        std::jthread server([&](std::stop_token end) {
            QDeadlineTimer timeout(6000);
            while (!end.stop_requested() && !timeout.hasExpired() && !record.released) {
                rfbProcessEvents(screen, 10000);
                if (record.pointer && record.key && screen->width == 160)
                    rfbNewFramebuffer(screen, pixels.data(), 320, 240, 8, 3, 4);
            }
            stop.request_stop();
        });
        QString failure;
        try {
            SSHTunnelManager::run(ssh, port, stop.get_token(), [&](int fd) {
                VNCClient::run(fd, display, stop.get_token(), []{});
            });
        } catch (const SessionError &error) { failure = error.message; }
        server.request_stop();
        server.join();
        rfbShutdownServer(screen, TRUE);
        rfbScreenCleanup(screen);
        QVERIFY2(failure.isEmpty(), qPrintable(failure));
        QVERIFY(gotFrame);
        QVERIFY(record.pointer && record.key);
        QVERIFY(resized);
        QVERIFY(record.released);
    }
};
QTEST_GUILESS_MAIN(TransportTest)
#include "TransportTest.moc"
