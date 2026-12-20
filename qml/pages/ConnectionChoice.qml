import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import PiLink
import "../components"

RowLayout {
    spacing: 18
    component Option: Panel {
        id: option
        required property bool usb
        readonly property bool hasPort: Devices.ethernetPorts.length > 0
        Layout.fillWidth: true
        Layout.preferredWidth: 1
        Layout.fillHeight: true
        Layout.minimumHeight: details.implicitHeight + 40
        border.color: action.hovered || action.visualFocus ? theme.accent : theme.line
        ColumnLayout {
            id: details
            anchors { fill: parent; margins: 20 }
            spacing: 12
            RowLayout {
                spacing: 12
                Rectangle {
                    implicitWidth: 44; implicitHeight: 44; radius: 12
                    color: option.usb ? theme.tint : theme.light ? "#e4efff" : "#1b3049"
                    Icon {
                        anchors.centerIn: parent; size: 25
                        glyph: option.usb ? "usb" : "ethernet"
                        color: option.usb ? theme.accent : theme.light ? "#245d9d" : "#89bfff"
                    }
                }
                Label {
                    text: option.usb ? qsTr("USB") : qsTr("Ethernet")
                    font.pixelSize: 21; font.weight: Font.DemiBold
                }
            }
            Label {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                wrapMode: Text.Wrap; color: theme.muted; lineHeight: 1.25
                text: option.usb ? qsTr("Conecta el USB-C de la Pi al PC con un cable de datos. Requiere USB Gadget.")
                                 : qsTr("Conecta la Pi al PC con un cable de red RJ45. Alimenta la placa por separado.")
            }
            Item { Layout.fillHeight: true }
            Label {
                visible: option.usb || Devices.ethernetPorts.length <= 1
                Layout.fillWidth: true; Layout.preferredHeight: 34
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight; textFormat: Text.PlainText
                color: theme.muted; font.pixelSize: 13
                text: !Devices.ready ? qsTr("Buscando interfaces…") : Devices.error ? qsTr("Detección no disponible")
                      : option.usb ? qsTr("Interfaces USB: %1").arg(Devices.usbCount)
                      : option.hasPort ? qsTr("Puerto del PC: %1").arg(Devices.ethernetPorts[0]) : qsTr("Sin puerto Ethernet disponible")
            }
            ComboBox {
                id: ports
                objectName: option.usb ? "" : "ethernetPorts"
                visible: !option.usb && count > 1
                Layout.fillWidth: true; Layout.preferredHeight: 34
                Accessible.name: qsTr("Puerto Ethernet del PC")
                model: option.usb ? [] : Devices.ethernetPorts
            }
            ActionButton {
                id: action
                objectName: option.usb ? "chooseUsb" : "chooseEthernet"
                Layout.fillWidth: true
                primary: true; trailing: true; symbol: "arrow"
                text: option.usb ? qsTr("Usar USB") : qsTr("Usar Ethernet")
                enabled: !Session.busy && (option.usb || ports.currentText !== "")
                onClicked: {
                    if (option.usb) Session.chooseUsb()
                    else Session.chooseEthernet(ports.currentText)
                }
            }
        }
    }
    Option { usb: true }
    Option { usb: false }
}
