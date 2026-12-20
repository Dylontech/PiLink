import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import PiLink
import "../components"

ColumnLayout {
    id: page
    spacing: 26
    readonly property bool failed: !!Devices.error
    Panel {
        visible: !Devices.devices.length
        Layout.fillWidth: true
        Layout.preferredHeight: Devices.choosing ? 224 : 264
        Layout.minimumHeight: Devices.choosing ? 140 : 222
        clip: true
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: theme.light ? "#fbffff" : "#14202a" }
            GradientStop { position: 1; color: theme.light ? "#d6f4ec" : "#102e2d" }
        }
        border.color: theme.light ? "#bbded8" : "#23413f"
        Image {
            id: art
            anchors { right: parent.right; bottom: parent.bottom; rightMargin: 1; bottomMargin: 1 }
            width: parent.width * 0.46
            height: parent.height - 2
            source: "qrc:/resources/icons/board.svg"
            sourceSize: Qt.size(804,500)
            fillMode: Image.PreserveAspectFit
            verticalAlignment: Image.AlignBottom
        }
        ColumnLayout {
            anchors { left: parent.left; leftMargin: 28; right: art.left; verticalCenter: parent.verticalCenter }
            spacing: 13
            RowLayout {
                spacing: 8
                visible: !Devices.choosing || page.failed
                Rectangle { implicitWidth: 8; implicitHeight: 8; radius: 4; color: page.failed ? theme.warning : theme.accent }
                Label {
                    text: page.failed ? qsTr("DETECCIÓN NO DISPONIBLE") : Devices.ready ? qsTr("DETECCIÓN ACTIVA") : qsTr("BUSCANDO INTERFACES")
                    font.pixelSize: 11; font.letterSpacing: 1.4; font.bold: true
                    color: page.failed ? theme.warning : theme.accent
                }
            }
            Label {
                Layout.fillWidth: true
                text: page.failed ? qsTr("No se pudo consultar la red") : Devices.choosing ? qsTr("¿Cómo quieres conectarte?") : qsTr("Esperando tu Raspberry Pi")
                font.pixelSize: page.width < 780 ? 21 : theme.title
                font.weight: Font.DemiBold
                wrapMode: Text.Wrap
            }
            Label {
                Layout.fillWidth: true
                text: page.failed ? Devices.error
                      : Devices.choosing ? qsTr("Elige el cable que usas con tu Raspberry Pi.")
                      : Devices.ethernet ? qsTr("Buscando el puerto %1 del PC…").arg(Devices.ethernet)
                      : qsTr("Conecta tu placa con un cable USB de datos. PiLink detectará la interfaz automáticamente.")
                textFormat: Text.PlainText
                color: theme.muted; lineHeight: 1.3; wrapMode: Text.Wrap
            }
            ActionButton {
                visible: !Devices.choosing
                Layout.topMargin: 7
                text: qsTr("Guía de conexión"); primary: true; symbol: "arrow"; trailing: true
                onClicked: root.section = 2
            }
        }
    }
    ConnectionChoice {
        visible: Devices.choosing
        Layout.fillWidth: true
        Layout.preferredHeight: 270
        Layout.maximumHeight: 290
    }
    Item { visible: Devices.choosing; Layout.fillHeight: true; Layout.topMargin: -page.spacing }
    RowLayout {
        visible: !Devices.choosing
        spacing: 10
        Label { text: Devices.ethernet ? qsTr("Ethernet directo") : qsTr("Interfaces USB"); font.pixelSize: 18; font.weight: Font.DemiBold }
        Rectangle {
            implicitWidth: 27; implicitHeight: 23; radius: 7; color: theme.hover
            Label { anchors.centerIn: parent; text: page.failed || !Devices.ready ? "–" : Devices.devices.length; color: theme.muted; font.pixelSize: 13 }
        }
        Item { Layout.fillWidth: true }
        Label { text: Devices.ethernet || qsTr("Ethernet por USB"); font.pixelSize: 13; color: theme.muted }
    }
    Panel {
        Layout.topMargin: -10
        Layout.fillWidth: true
        Layout.fillHeight: true
        visible: !Devices.choosing && !Devices.devices.length
        ColumnLayout {
            anchors.centerIn: parent
            spacing: 10
            Rectangle {
                Layout.alignment: Qt.AlignHCenter
                implicitWidth: 56; implicitHeight: 56; radius: 28; color: theme.hover
                Icon { anchors.centerIn: parent; glyph: page.failed ? "info" : Devices.ethernet ? "ethernet" : "usb"; size: 26 }
            }
            Label {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 4
                text: page.failed ? qsTr("Estado desconocido") : Devices.ready ? qsTr("No hay interfaces USB conectadas") : qsTr("Buscando…")
                font.pixelSize: 16; font.weight: Font.DemiBold
            }
            Label {
                Layout.alignment: Qt.AlignHCenter
                text: page.failed && Devices.ethernet ? qsTr("Revisa el puerto o pulsa Cambiar conexión.")
                      : page.failed ? qsTr("Comprueba los permisos y vuelve a intentar.") : qsTr("Las interfaces detectadas aparecerán aquí.")
                color: theme.muted
            }
        }
    }
    ConnectionForm {
        visible: Devices.devices.length > 0
        Layout.topMargin: -10
        Layout.fillWidth: true
        Layout.fillHeight: true
    }
}
