#include "connection/ConnectionManager.h"
#include "vnc/FramebufferRenderer.h"
#include "devices/DeviceManager.h"
#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <unistd.h>
#include <csignal>

int main(int argc, char **argv)
{
    if (geteuid() == 0) {
        qCritical("PiLink no se ejecuta como root.");
        return 1;
    }
    std::signal(SIGPIPE, SIG_IGN);
    QGuiApplication app(argc, argv);
    app.setApplicationName("PiLink");
    app.setOrganizationName("PiLink");
    QQuickStyle::setStyle("Basic");
    QCommandLineParser options;
    options.addHelpOption();
    options.addOption({"smoke-test", "Comprueba el arranque y cierra la ventana."});
    options.addOption({"usb", "Abre directamente el modo USB Gadget."});
    options.addOption({"ethernet", "Abre directamente este puerto Ethernet físico.", "interfaz"});
    options.process(app);
    if (options.isSet("ethernet") && (options.value("ethernet").isEmpty() || options.isSet("usb")))
        options.showHelp(1);
    LinkChoice choice;
    if (options.isSet("ethernet"))
        choice = {LinkChoice::Ethernet, options.value("ethernet")};
    else if (options.isSet("usb"))
        choice.mode = LinkChoice::Usb;
    DeviceManager devices(choice);
    ConnectionManager session(devices);
    qmlRegisterType<FramebufferRenderer>("PiLink", 1, 0, "RemoteDisplay");
    qmlRegisterSingletonInstance("PiLink", 1, 0, "Session", &session);
    qmlRegisterSingletonInstance("PiLink", 1, 0, "Devices", &devices);
    QQmlApplicationEngine engine;
    const bool smoke = options.isSet("smoke-test");
    bool warnings = false;
    QObject::connect(&engine, &QQmlEngine::warnings, &app, [&](const auto &) { warnings = true; });
    engine.load(QUrl("qrc:/qml/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;
    if (smoke) {
        QTimer::singleShot(1800, &app, [&] {
            auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
            const auto snapshot = window->grabWindow();
            const auto path = qEnvironmentVariable("PILINK_SCREENSHOT");
            if (devices.choosing())
                qInfo() << app.platformName() << "USB:" << devices.usbCount()
                        << "Ethernet:" << devices.ethernetPorts() << devices.error();
            else
                qInfo() << app.platformName() << "Interfaces:" << devices.devices().size() << devices.error();
            app.exit(warnings || !devices.ready() || snapshot.isNull() || (!path.isEmpty() && !snapshot.save(path)));
        });
    }
    return app.exec();
}
