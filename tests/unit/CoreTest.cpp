#include "devices/UsbDetector.h"
#include "connection/ConnectionManager.h"
#include "input/InputManager.h"
#include "ssh/SSHManager.h"
#include <QtTest>

class CoreTest : public QObject {
    Q_OBJECT
private slots:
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
    void linkLocal() {
        QNetworkAddressEntry local;
        local.setIp(QHostAddress("fe80::1%eno1"));
        local.setPrefixLength(64);
        QVERIFY(UsbDetector::isPeer(local, QHostAddress("fe80::2%eno1")));
        for (auto ip : {"fe80::1%eno1", "fe80::2", "fe80::2%wlan0", "fe80:1::2%eno1",
                        "ff02::1%eno1", "2001:db8::1%eno1", "::1", "169.254.1.1"})
            QVERIFY(!UsbDetector::isPeer(local, QHostAddress(ip)));
        QVERIFY(UsbDetector::scan("lo").devices.isEmpty());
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
