#include "connection/ConnectionManager.h"
#include "vnc/FramebufferRenderer.h"
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QtTest>

// Only the list shown by QML is a fixture. Network authorization uses the real detector.
class Fixture : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList devices MEMBER devices NOTIFY changed)
    Q_PROPERTY(bool ready READ ready CONSTANT)
    Q_PROPERTY(QString error READ error CONSTANT)
    Q_PROPERTY(QString ethernet MEMBER ethernet NOTIFY changed)
    Q_PROPERTY(bool choosing MEMBER choosing NOTIFY changed)
    Q_PROPERTY(QStringList ethernetPorts MEMBER ethernetPorts NOTIFY changed)
    Q_PROPERTY(int usbCount READ usbCount CONSTANT)
public:
    bool choosing = true;
    QStringList ethernetPorts;
    int usbCount() const { return 0; }
    QString ethernet;
    QVariantList devices;
    bool ready() const { return true; }
    QString error() const { return {}; }
signals:
    void changed();
};

class UiTest : public QObject {
    Q_OBJECT
private slots:
    void hotplug() {
        QCoreApplication::setOrganizationName("PiLinkTests");
        QStandardPaths::setTestModeEnabled(true);
        QQuickStyle::setStyle("Basic");
        Fixture fixture;
        DeviceManager devices;
        ConnectionManager session(devices);
        connect(&devices, &DeviceManager::changed, &fixture, [&] {
            if (fixture.choosing == devices.choosing() && fixture.ethernet == devices.ethernet())
                return;
            fixture.devices.clear();
            fixture.choosing = devices.choosing();
            fixture.ethernet = devices.ethernet();
            emit fixture.changed();
        });
        qmlRegisterType<FramebufferRenderer>("PiLink", 1, 0, "RemoteDisplay");
        qmlRegisterSingletonInstance("PiLink", 1, 0, "Session", &session);
        qmlRegisterSingletonInstance("PiLink", 1, 0, "Devices", &fixture);
        QQmlApplicationEngine engine;
        QSignalSpy warnings(&engine, &QQmlEngine::warnings);
        engine.load(QUrl("qrc:/qml/Main.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        auto *address = window->findChild<QQuickItem *>("address");
        auto *candidates = window->findChild<QQuickItem *>("ipCandidates");
        auto *status = window->findChild<QQuickItem *>("discoveryStatus");
        auto *login = window->findChild<QQuickItem *>("login");
        auto *secret = window->findChild<QQuickItem *>("secret");
        auto *probe = window->findChild<QQuickItem *>("probe");
        auto *desktop = window->findChild<QQuickItem *>("openDesktop");
        auto *launch = window->findChild<QQuickItem *>("launchWayVnc");
        auto *usb = window->findChild<QQuickItem *>("chooseUsb");
        auto *ethernet = window->findChild<QQuickItem *>("chooseEthernet");
        auto *ports = window->findChild<QQuickItem *>("ethernetPorts");
        auto *change = window->findChild<QQuickItem *>("changeConnection");
        QVERIFY(address && candidates && status && login && secret && probe && launch);
        QVERIFY(usb && ethernet && ports && change);
        window->resize(860, 620);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        auto click = [window](QQuickItem *item) {
            QTest::mouseClick(window, Qt::LeftButton, {}, item->mapToScene(item->boundingRect().center()).toPoint());
        };
        QVERIFY(usb->isVisible() && ethernet->isVisible() && !change->isVisible());
        QVERIFY(usb->isEnabled() && !ethernet->isEnabled());
        click(usb);
        QTRY_VERIFY(!devices.choosing() && devices.ethernet().isEmpty());
        QVERIFY(!usb->isVisible() && change->isVisible());
        QVERIFY(!launch->property("checked").toBool());
        QVERIFY(!address->isVisible());
        fixture.devices << QVariantMap{{"name","test-usb"}, {"running",true}, {"product","Test"},
                                      {"locals",QStringList{"10.12.194.2"}}, {"peers",QStringList{"10.12.194.1"}},
                                      {"suggestion","10.12.194.1"}};
        emit fixture.changed();
        QTRY_VERIFY(address->isVisible());
        QTRY_COMPARE(address->property("text").toString(), QString("10.12.194.1"));
        auto gadget = fixture.devices.first().toMap();
        gadget["allowIpv6"] = true;
        gadget["locals"] = QStringList{"fe80::1%test-usb"};
        gadget["peers"] = QStringList{};
        gadget["suggestion"] = "";
        gadget["txErrors"] = true;
        fixture.devices[0] = gadget;
        emit fixture.changed();
        QTRY_VERIFY(address->property("text").toString().isEmpty());
        QVERIFY(status->property("text").toString().contains("errores de transmisión"));
        const QString usbIp = "fe80::1234:5678:9abc:def0%test-usb";
        gadget["txErrors"] = false;
        gadget["peers"] = QStringList{usbIp};
        gadget["suggestion"] = usbIp;
        fixture.devices[0] = gadget;
        emit fixture.changed();
        QTRY_COMPARE(address->property("text").toString(), usbIp);
        QVERIFY(!probe->isEnabled());
        login->setProperty("text", "test");
        secret->setProperty("text", "test-only");
        QTRY_VERIFY(probe->isEnabled());
        QVERIFY(QMetaObject::invokeMethod(probe, "clicked"));
        QCOMPARE(session.state(), ConnectionManager::Error);
        QVERIFY(!session.busy());
        QVERIFY(secret->property("text").toString().isEmpty());
        launch->setProperty("checked", true);
        secret->setProperty("text", "pending-secret");
        click(change);
        QTRY_VERIFY(devices.choosing() && usb->isVisible());
        QTRY_VERIFY(!address->isVisible());
        QVERIFY(secret->property("text").toString().isEmpty());
        QVERIFY(address->property("text").toString().isEmpty());
        QVERIFY(!launch->property("checked").toBool());
        fixture.ethernetPorts = {"test-port", "eno1"};
        emit fixture.changed();
        QTRY_VERIFY(ports->isVisible() && ethernet->isEnabled());
        ports->setProperty("currentIndex", 1);
        click(ethernet);
        QTRY_COMPARE(devices.ethernet(), QString("eno1"));
        fixture.devices << QVariantMap{{"name","eno1"}, {"running",true}, {"product","Ethernet directo"},
            {"locals",QStringList{"fe80::1%eno1"}}, {"peers",QStringList{}}, {"suggestion",""}};
        emit fixture.changed();
        QVERIFY(address->property("text").toString().isEmpty());
        QVariantMap wired = fixture.devices.first().toMap();
        const QString pi = "fe80::da3a:ddff:fe00:1234%eno1";
        wired["peers"] = QStringList{pi};
        wired["suggestion"] = pi;
        fixture.devices[0] = wired;
        emit fixture.changed();
        QTRY_COMPARE_WITH_TIMEOUT(address->property("text").toString(), pi, 1000);
        QVERIFY(!candidates->isVisible());
        wired["peers"] = QStringList{"fe80::2%eno1", pi};
        wired["suggestion"] = "";
        fixture.devices[0] = wired;
        emit fixture.changed();
        QTRY_VERIFY(candidates->isVisible());
        QVERIFY(address->property("text").toString().isEmpty());
        QVERIFY(QMetaObject::invokeMethod(candidates, "activated", Q_ARG(int, 1)));
        QCOMPARE(address->property("text").toString(), pi);
        wired["locals"] = QStringList{};
        wired["peers"] = QStringList{};
        fixture.devices[0] = wired;
        emit fixture.changed();
        QVERIFY(address->isEnabled() && login->isEnabled() && secret->isEnabled());
        QVERIFY(desktop);
        // Type through Qt, not setProperty: a disabled field must fail this test.
        for (auto *field : {address, login, secret}) {
            field->forceActiveFocus();
            QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
            QTest::keyClick(window, Qt::Key_1);
            QCOMPARE(field->property("text").toString(), QString("1"));
        }
        QVERIFY(!probe->isEnabled() && !desktop->isEnabled());
        address->setProperty("text", "fe80::2%eno1");
        wired["locals"] = QStringList{"fe80::1%eno1"};
        wired["peers"] = QStringList{"fe80::3%eno1"};
        wired["suggestion"] = "fe80::3%eno1";
        fixture.devices[0] = wired;
        emit fixture.changed();
        QTRY_VERIFY(probe->isEnabled() && desktop->isEnabled());
        QCOMPARE(address->property("text").toString(), QString("fe80::2%eno1"));
        QCOMPARE(login->property("text").toString(), QString("1"));
        QCOMPARE(secret->property("text").toString(), QString("1"));
        wired["running"] = false;
        fixture.devices[0] = wired;
        emit fixture.changed();
        QVERIFY(secret->property("text").toString().isEmpty());
        QVERIFY(address->isEnabled() && login->isEnabled() && secret->isEnabled());
        QVERIFY(!probe->isEnabled() && !desktop->isEnabled());
        click(change);
        QTRY_VERIFY(devices.choosing());
        QTRY_VERIFY(!address->isVisible());
        fixture.ethernetPorts = {"eno1"};
        emit fixture.changed();
        QTRY_VERIFY(!ports->isVisible() && ethernet->isEnabled());
        click(ethernet);
        QTRY_COMPARE(devices.ethernet(), QString("eno1"));
        click(change);
        QTRY_VERIFY(devices.choosing());
        click(usb);
        QTRY_VERIFY(!devices.choosing() && devices.ethernet().isEmpty());
        QVERIFY(address->property("text").toString().isEmpty());
        for (int section : {2,3,0}) {
            window->setProperty("section",section);
            QTest::qWait(40);
            QVERIFY(!window->grabWindow().isNull());
        }
        QCOMPARE(warnings.size(), 0);
    }
};
QTEST_MAIN(UiTest)
#include "UiTest.moc"
