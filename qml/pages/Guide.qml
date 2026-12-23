import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import PiLink
import "../components"

ScrollView {
    contentWidth: availableWidth
    ColumnLayout {
        width: parent.width
        spacing: theme.gap
        Repeater {
            model: [
                [qsTr("Prepara la microSD"), qsTr("En Raspberry Pi Imager elige Raspberry Pi OS de 64 bits con escritorio. Crea un usuario y habilita SSH con una clave pública o contraseña. En Lite no hay escritorio gráfico.")],
                Devices.choosing
                    ? [qsTr("USB"), qsTr("Activa USB Gadget en la Raspberry Pi. En la Pi 4B conecta un cable de datos al puerto USB-C de la placa y comprueba que el PC suministre suficiente energía.")]
                    : Devices.ethernet
                    ? [qsTr("Conecta por Ethernet"), qsTr("Alimenta la Pi por separado y conecta el cable de red directamente al puerto %1 del PC. No necesitas USB Gadget.").arg(Devices.ethernet)]
                    : [qsTr("Activa USB Gadget"), qsTr("En Trixie comprueba que rpi-usb-gadget esté instalado. Habilítalo con sudo rpi-usb-gadget on y reinicia la Pi. Si ya está activo, no necesitas cambiarlo.")],
                Devices.choosing
                    ? [qsTr("Ethernet"), qsTr("Usa un cable RJ45 directo entre el PC y la Pi. Alimenta la placa por separado. Elige el puerto del PC en Dispositivos. Sin DHCP, configura un perfil de enlace local.")]
                    : Devices.ethernet
                    ? [qsTr("Comprueba el enlace local"), qsTr("Sin router ni DHCP, ambos extremos necesitan una IP de enlace local. Si no hay sugerencia, escribe la IPv6 de la Pi que empieza por fe80::. PiLink añade el puerto seleccionado.")]
                    : [qsTr("Conecta el cable de datos"), qsTr("En la Pi 4B utiliza el puerto USB-C con alimentación suficiente. PiLink busca la IP en el cable. Con Raspberry Pi USB Gadget también admite IPv6 local sin DHCP.")],
                [qsTr("Verifica la identidad"), qsTr("Elige la interfaz y la IP de la Pi. Compara la huella SSH con una obtenida por un medio de confianza antes de aceptarla. Puedes probar SSH sin abrir el escritorio.")],
                [qsTr("Prepara el escritorio"), qsTr("Necesitas una sesión Wayland de tu usuario con una salida activa, wlr-randr y WayVNC escuchando solo en 127.0.0.1:5900. Consulta HARDWARE_SETUP.md para la configuración sin monitor.")]
            ]
            Panel {
                required property var modelData
                required property int index
                Layout.fillWidth: true
                implicitHeight: details.implicitHeight + 36
                RowLayout {
                    id: details
                    anchors { left: parent.left; right: parent.right; top: parent.top; margins: 18 }
                    spacing: 16
                    Rectangle {
                        color: theme.tint; radius: 18; implicitWidth: 36; implicitHeight: 36
                        Layout.alignment: Qt.AlignTop
                        Text { anchors.centerIn: parent; color: theme.accent; text: index + 1; font.bold: true }
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        Label { text: modelData[0]; font.bold: true; font.pixelSize: 16 }
                        Label { text: modelData[1]; color: theme.muted; wrapMode: Text.Wrap; Layout.fillWidth: true; lineHeight: 1.3 }
                    }
                }
            }
        }
    }
}
