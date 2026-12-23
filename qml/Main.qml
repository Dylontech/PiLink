import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtCore
import PiLink
import "components"
import "themes"
import "pages"
import "dialogs"

ApplicationWindow {
    id: root
    width: 1120; height: 740
    minimumWidth: 860; minimumHeight: 620
    visible: true
    title: "PiLink"
    property int section: 0
    readonly property bool full: visibility === Window.FullScreen
    property bool wasMaximized: false
    function toggleFullScreen() {
        if (full) {
            if (wasMaximized) showMaximized()
            else showNormal()
        } else {
            wasMaximized = visibility === Window.Maximized
            showFullScreen()
        }
    }
    Shortcut { sequence: "F11"; enabled: root.section === 1; onActivated: root.toggleFullScreen() }
    VerifyHost {}
    Connections {
        target: Session
        function onChanged() {
            if (Session.state === Session.Connected) root.section = 1
            else if (root.section === 1) {
                if (root.full) root.toggleFullScreen()
                root.section = 0
            }
        }
    }
    readonly property var titles: [qsTr("Dispositivos"), qsTr("Escritorio"), qsTr("Guía de conexión"), qsTr("Diagnóstico")]
    Theme { id: theme }
    Settings { property alias light: theme.light }
    color: theme.base
    font.pixelSize: theme.body
    palette.window: theme.panel
    palette.windowText: theme.text
    palette.button: theme.hover
    palette.buttonText: theme.text
    palette.base: theme.base
    palette.text: theme.text
    palette.placeholderText: theme.muted
    palette.highlight: theme.accent
    palette.highlightedText: "#08271e"
    RowLayout {
        anchors.fill: parent
        spacing: 0
        Rectangle {
            Layout.preferredWidth: 216
            visible: !root.full
            Layout.fillHeight: true
            color: theme.panel
            Rectangle { anchors.right: parent.right; height: parent.height; width: 1; color: theme.line }
            ColumnLayout {
                anchors { fill: parent; margins: 16; topMargin: 28; bottomMargin: 22 }
                spacing: 6
                RowLayout {
                    Layout.leftMargin: 8; Layout.bottomMargin: 36; spacing: 9
                    Image { source: "qrc:/resources/icons/logo.svg"; sourceSize: Qt.size(38,38) }
                    Label { text: "PiLink"; font.pixelSize: 25; font.bold: true; font.letterSpacing: -0.7 }
                }
                component Heading: Label {
                    Layout.leftMargin: 14; Layout.bottomMargin: 7
                    color: theme.muted; font.pixelSize: 11; font.bold: true; font.letterSpacing: 1.3
                }
                component Nav: ActionButton {
                    required property int page
                    text: root.titles[page]
                    Layout.fillWidth: true
                    nav: true; selected: root.section === page
                    onClicked: root.section = page
                }
                Heading { text: qsTr("PRINCIPAL") }
                Nav { page: 0; symbol: "devices" }
                Nav { page: 1; symbol: "desktop"; enabled: Session.state === Session.Connected; hint: qsTr("Requiere una sesión gráfica") }
                Heading { text: qsTr("SOPORTE"); Layout.topMargin: 26 }
                Nav { page: 2; symbol: "help" }
                Nav { page: 3; symbol: "pulse" }
                Item { Layout.fillHeight: true }
                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.line }
                ActionButton {
                    Layout.topMargin: 8; Layout.fillWidth: true; nav: true
                    symbol: theme.light ? "moon" : "sun"
                    text: theme.light ? qsTr("Tema oscuro") : qsTr("Tema claro")
                    onClicked: theme.light = !theme.light
                }
            }
        }
        ColumnLayout {
            Layout.fillWidth: true; Layout.fillHeight: true
            Layout.margins: root.full ? 8 : root.width < 990 ? 22 : 36
            Layout.topMargin: root.full ? 8 : 28; Layout.bottomMargin: root.full ? 8 : 20
            spacing: 24
            RowLayout {
                visible: !root.full
                Label { text: root.titles[root.section]; font.pixelSize: theme.title; font.bold: true; Layout.fillWidth: true }
                ActionButton {
                    objectName: "changeConnection"
                    visible: root.section === 0 && !Devices.choosing
                    enabled: !Session.busy
                    text: qsTr("Cambiar conexión"); symbol: "devices"
                    onClicked: Session.changeConnection()
                }
                ActionButton { text: qsTr("Actualizar"); symbol: "refresh"; visible: root.section !== 2 && root.section !== 1; onClicked: Devices.refresh() }
            }
            StackLayout {
                currentIndex: root.section
                Layout.fillWidth: true; Layout.fillHeight: true
                Dashboard {}
                Desktop {}
                Guide {}
                Panel {
                    ColumnLayout {
                        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 24 }
                        spacing: 18
                        Label { text: qsTr("Detección de red"); font.bold: true; font.pixelSize: 18 }
                        Label {
                            Layout.fillWidth: true; wrapMode: Text.Wrap
                            textFormat: Text.PlainText
                            text: Devices.error || (Devices.choosing ? qsTr("Interfaces USB: %1 · Puertos Ethernet: %2").arg(Devices.usbCount).arg(Devices.ethernetPorts.join(", ") || qsTr("ninguno"))
                                                    : Devices.ethernet ? qsTr("Ethernet directo: %1").arg(Devices.ethernet)
                                                                    : qsTr("Interfaces Ethernet USB: %1").arg(Devices.devices.length))
                        }
                        Repeater {
                            model: Devices.devices
                            Label {
                                required property var modelData
                                Layout.fillWidth: true; wrapMode: Text.Wrap; textFormat: Text.PlainText
                                text: modelData.name + " · " + modelData.product + " · " + (modelData.locals.join(", ") || qsTr("Sin IP"))
                            }
                        }
                        Label {
                            Layout.fillWidth: true; wrapMode: Text.Wrap; lineHeight: 1.4; color: theme.muted
                            text: Devices.choosing ? qsTr("Elige USB o Ethernet en Dispositivos para consultar las direcciones de ese enlace.")
                                  : Devices.ethernet ? qsTr("PiLink consulta los vecinos del puerto elegido. Si no encuentra una IP, busca raspberrypi.local por mDNS y prueba un eco IPv6 solo en ese enlace.")
                                                   : qsTr("PiLink consulta los vecinos USB y la puerta de enlace. Con un único adaptador Raspberry Pi USB Gadget puede buscar también por mDNS y eco IPv6 en ese cable.")
                        }
                    }
                }
            }
            RowLayout {
                spacing: 8
                visible: !root.full
                Icon { glyph: "lock"; size: 15 }
                Label { text: qsTr("Conexiones cifradas por SSH"); color: theme.muted; font.pixelSize: 12 }
                Item { Layout.fillWidth: true }
                Label { text: "PiLink 0.1.0"; color: theme.muted; font.pixelSize: 12 }
            }
        }
    }
}
