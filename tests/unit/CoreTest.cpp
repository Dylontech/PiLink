#include "devices/UsbDetector.h"
#include "connection/ConnectionManager.h"
#include "input/InputManager.h"
#include "network/LinkDiscovery.h"
#include "ssh/SSHManager.h"
#include "Inspect.h"
#include <QLocalServer>
#include <QProcess>
#include <QtTest>

class CoreTest : public QObject {
    Q_OBJECT
private slots:
    void temporaryDisplay() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QLocalServer socket;
        QVERIFY(socket.listen(dir.filePath("wayland-0")));
        // Exercise the actual heredoc and fd 3, with fixtures confined to this shell.
        QString script = QString::fromUtf8(startDisplay);
        script.replace("XDG_RUNTIME_DIR=/run/user/$UID", "XDG_RUNTIME_DIR=$PWD");
        const QString fixtures = R"bash(
wlr-randr() { printf 'NOOP-1\n  Enabled: yes\n'; }
timeout() { shift; "$@"; }
wayvnc() {
    [[ $* == '--config=/dev/null 127.0.0.1 5900' ]] || exit 1
    echo "$BASHPID" > started
    exec sleep 10
}
ss() {
    if [[ $1 == -H && $2 == -ltnp && -s started ]]; then
        echo "LISTEN 0 10 127.0.0.1:5900 0.0.0.0:* users:((wayvnc,pid=$(cat started),fd=7))"
    fi
}
export -f wlr-randr timeout wayvnc ss
)bash";
        QProcess helper;
        helper.setWorkingDirectory(dir.path());
        helper.start("bash", {"-c", fixtures + script});
        QVERIFY2(helper.waitForReadyRead(3000), helper.readAllStandardError().constData());
        QCOMPARE(helper.readLine(), QByteArray("ready\n"));
        QCOMPARE(helper.write("\n"), 1);
        QVERIFY(helper.waitForBytesWritten());
        QVERIFY(!helper.waitForFinished(150));
        helper.closeWriteChannel();
        QVERIFY(helper.waitForFinished(2000));
        QCOMPARE(helper.exitCode(), 0);
        QFile pid(dir.filePath("started"));
        QVERIFY(pid.open(QIODevice::ReadOnly));
        const auto child = pid.readAll().trimmed().toLongLong();
        QVERIFY(child > 0);
        QVERIFY(!QFile::exists(QString("/proc/%1").arg(child)));

        helper.start("bash", {"-c", fixtures + "ss() { echo 'LISTEN 0 10 0.0.0.0:5900 *:*'; }; export -f ss\n" + script});
        QVERIFY(helper.waitForFinished(2000));
        QVERIFY(helper.exitCode() != 0);
        QVERIFY(helper.readAllStandardOutput().isEmpty());
    }
    void inspect() {
        const auto ready = Inspection::parse("model=Pi 4\nos=Trixie\narch=aarch64\nstatus=ready\n");
        QVERIFY(ready.ready());
        QCOMPARE(ready.system, QString("Pi 4 · Trixie · aarch64"));
        for (const auto code : {"no-wayvnc", "no-output", "no-session", "public", "no-listener", "unknown", ""}) {
            const auto missing = Inspection::parse(QByteArray("status=") + code);
            QVERIFY(!missing.ready());
            QVERIFY(!missing.description().isEmpty());
        }
    }
    void validation() {
        DeviceManager manager;
        ConnectionManager session(manager);
        session.start("lo", "127.0.0.1", "root", {}, false);
        QCOMPARE(session.state(), ConnectionManager::Error);
        QVERIFY(!session.busy());
        session.start("lo", "127.0.0.1", "user", {}, true);
        QCOMPARE(session.state(), ConnectionManager::Error);
        QVERIFY(!session.busy());
        session.start("lo", "127.0.0.1", "user;command", {}, true);
        QVERIFY(session.message().contains("usuario"));
    }
    void coordinates() {
        const QSize remote(1920, 1080);
        const auto view = InputManager::viewport({1000,1000}, remote);
        QCOMPARE(view, QRectF(0,218.75,1000,562.5));
        QCOMPARE(InputManager::position({500,500},view,remote), QPoint(960,540));
        QCOMPARE(InputManager::position({1100,900},view,remote), QPoint(1919,1079));
        QCOMPARE(InputManager::buttons(Qt::LeftButton | Qt::RightButton), 5);
    }
    void keyboard() {
        QKeyEvent letter(QEvent::KeyPress, Qt::Key_Ntilde, Qt::NoModifier, "ñ");
        QCOMPARE(InputManager::keysym(letter), 0xf1u);
        QKeyEvent control(QEvent::KeyPress, Qt::Key_Control, Qt::ControlModifier);
        QCOMPARE(InputManager::keysym(control), 0xffe3u);
        QKeyEvent native(QEvent::KeyPress, Qt::Key_Dead_Acute, Qt::NoModifier, 8, 0xfe51, 0);
        QCOMPARE(InputManager::keysym(native), 0xfe51u);
    }
    void piAnswer() {
        // Legacy unicast response with a compressed owner name.
        const auto packet = QByteArray::fromHex(
            "123484000001000100000000"
            "0b7261737062657272797069056c6f63616c0000010001"
            "c00c000100010000000a00040a0cc207");
        const QHostAddress sender("10.12.194.7");
        QVERIFY(LinkDiscovery::answersPiQuery(packet, 0x1234, sender));
        QVERIFY(!LinkDiscovery::answersPiQuery(packet, 0x1235, sender));
        QVERIFY(!LinkDiscovery::answersPiQuery(packet, 0x1234, QHostAddress("10.12.194.8")));
        QVERIFY(!LinkDiscovery::answersPiQuery(packet.chopped(1), 0x1234, sender));
        auto modified = packet;
        modified.replace("raspberrypi", "anotherhost");
        QVERIFY(!LinkDiscovery::answersPiQuery(modified, 0x1234, sender));
        modified = packet;
        modified[2] = 0;
        QVERIFY(!LinkDiscovery::answersPiQuery(modified, 0x1234, sender));
    }
    void peerSelection() {
        QNetworkAddressEntry v4, otherLocal, v6;
        v4.setIp(QHostAddress("10.12.194.2"));
        v4.setPrefixLength(28);
        v4.setBroadcast(QHostAddress("10.12.194.15"));
        otherLocal = v4;
        otherLocal.setIp(QHostAddress("10.12.194.3"));
        v6.setIp(QHostAddress("fe80::1%eno1"));
        v6.setPrefixLength(64);
        const QList<QNetworkAddressEntry> locals{v4, otherLocal, v6};
        QMap<QString, QString> neighbors{{"10.12.194.2", "pc"}, {"10.12.194.3", "pc"},
            {"192.168.1.1", "other"}, {"fe80::2%wlan0", "other"}, {"10.12.194.15", "broadcast"}};
        QVERIFY(UsbDetector::selectPeers(locals, neighbors).addresses.isEmpty());
        neighbors.insert("fe80::2%eno1", "board");
        QCOMPARE(UsbDetector::selectPeers(locals, neighbors).suggestion, "fe80::2%eno1");
        neighbors.insert("10.12.194.7", "board");
        const auto dual = UsbDetector::selectPeers(locals, neighbors);
        QCOMPARE(dual.addresses.size(), 2);
        QCOMPARE(dual.suggestion, "10.12.194.7");
        neighbors["10.12.194.7"] = "different";
        QVERIFY(UsbDetector::selectPeers(locals, neighbors).suggestion.isEmpty());
        neighbors.insert("10.12.194.8", "different");
        QVERIFY(UsbDetector::selectPeers({v4}, neighbors).suggestion.isEmpty());
    }
    void linkLocal() {
        QNetworkAddressEntry local;
        local.setIp(QHostAddress("fe80::1%eno1"));
        local.setPrefixLength(64);
        QVERIFY(UsbDetector::isPeer(local, QHostAddress("fe80::2%eno1")));
        for (auto ip : {"fe80::1%eno1", "fe80::2", "fe80::2%wlan0", "fe80:1::2%eno1",
                        "ff02::1%eno1", "2001:db8::1%eno1", "::1", "169.254.1.1"})
            QVERIFY(!UsbDetector::isPeer(local, QHostAddress(ip)));
        QVERIFY(UsbDetector::scan({LinkChoice::Ethernet, "lo"}).devices.isEmpty());
    }
    void connectionChoice() {
        DeviceManager manager;
        ConnectionManager session(manager);
        QVERIFY(manager.choosing());
        QTRY_VERIFY(manager.ready());
        QVERIFY(manager.devices().isEmpty());
        QVERIFY(!manager.ethernetPorts().contains("lo"));
        session.chooseEthernet({});
        QVERIFY(manager.choosing());
        session.chooseUsb();
        QVERIFY(!manager.choosing());
        QVERIFY(manager.ethernet().isEmpty());
        QVERIFY(manager.scanning());
        // Switch before the USB result is delivered, then select an invalid port.
        session.changeConnection();
        session.chooseEthernet("lo");
        session.chooseUsb();
        QCOMPARE(manager.ethernet(), QString("lo"));
        QTRY_VERIFY(manager.ready());
        QVERIFY(manager.devices().isEmpty());
        QVERIFY(!manager.error().isEmpty());
        session.changeConnection();
        QVERIFY(manager.choosing());
        QVERIFY(manager.error().isEmpty());
        QTRY_VERIFY(manager.ready());
        QVERIFY(manager.devices().isEmpty());
    }
    void subnet() {
        QNetworkAddressEntry local;
        local.setIp(QHostAddress("10.12.194.2"));
        local.setPrefixLength(28);
        local.setBroadcast(QHostAddress("10.12.194.15"));
        QVERIFY(UsbDetector::isPeer(local, QHostAddress("10.12.194.1")));
        QVERIFY(UsbDetector::isPeer(local, QHostAddress("10.12.194.14")));
        for (auto ip : {"10.12.194.0", "10.12.194.2", "10.12.194.15", "10.12.194.16", "127.0.0.1", "::1", "bad"})
            QVERIFY(!UsbDetector::isPeer(local, QHostAddress(ip)));
    }
};
QTEST_GUILESS_MAIN(CoreTest)
#include "CoreTest.moc"
