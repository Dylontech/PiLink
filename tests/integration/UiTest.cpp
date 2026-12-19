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
public:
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
        auto *login = window->findChild<QQuickItem *>("login");
        auto *secret = window->findChild<QQuickItem *>("secret");
        auto *probe = window->findChild<QQuickItem *>("probe");
        QVERIFY(address && login && secret && probe);
        QVERIFY(!address->isVisible());
        fixture.devices << QVariantMap{{"name","test-usb"}, {"running",true}, {"product","Test"},
                                      {"locals",QStringList{"10.12.194.2"}}, {"peers",QStringList{"10.12.194.1"}}};
        emit fixture.changed();
        QTRY_VERIFY(address->isVisible());
        QTRY_COMPARE(address->property("text").toString(), QString("10.12.194.1"));
        QVERIFY(!probe->isEnabled());
        login->setProperty("text", "test");
        secret->setProperty("text", "test-only");
        QTRY_VERIFY(probe->isEnabled());
        QVERIFY(QMetaObject::invokeMethod(probe, "clicked"));
        QCOMPARE(session.state(), ConnectionManager::Error);
        QVERIFY(!session.busy());
        QVERIFY(secret->property("text").toString().isEmpty());
        fixture.devices.clear();
        fixture.ethernet = "eno1";
        emit fixture.changed();
        QTRY_VERIFY(!address->isVisible());
        fixture.devices << QVariantMap{{"name","eno1"}, {"running",true}, {"product","Ethernet directo"},
            {"locals",QStringList{"fe80::1%eno1"}}, {"peers",QStringList{"fe80::da3a:ddff:fe00:1234%eno1"}}};
        emit fixture.changed();
        QTRY_COMPARE_WITH_TIMEOUT(address->property("text").toString(), QString("fe80::da3a:ddff:fe00:1234%eno1"), 1000);
        fixture.ethernet.clear();
        fixture.devices.clear();
        emit fixture.changed();
        QTRY_VERIFY(!address->isVisible());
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
