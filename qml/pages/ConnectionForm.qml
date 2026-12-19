import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import PiLink
import "../components"

Panel {
    id: form
    readonly property var nic: Devices.devices[interfaces.currentIndex] || null
    readonly property bool usable: !!nic && nic.running && nic.locals.length > 0
    readonly property bool valid: usable && !!host.text && !!user.text && (agent.checked || !!password.text)
    function connectToPi(desktop) {
        if (!valid || Session.busy) return
        Session.start(nic.name, host.text.trim(), user.text.trim(), agent.checked ? "" : password.text, desktop)
        password.clear()
    }
    onNicChanged: {
        host.text = nic && nic.peers.length && (!Devices.ethernet || nic.peers.length === 1) ? nic.peers[0] : ""
        password.clear()
    }
    ScrollView {
        anchors { fill: parent; margins: 22 }
        contentWidth: availableWidth
        ColumnLayout {
            width: parent.width
            spacing: 16
            RowLayout {
                Layout.fillWidth: true
                ComboBox {
                    id: interfaces
                    Layout.preferredWidth: 185
                    enabled: !Session.busy
                    model: Devices.devices
                    textRole: "name"
                }
                Label {
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    color: theme.muted
                    text: !form.nic ? "" : (form.nic.likelyPi ? qsTr("Posible Raspberry Pi") : form.nic.product || qsTr("Adaptador USB"))
                          + "  ·  " + (!form.nic.running ? qsTr("Sin enlace") : form.nic.locals.join(", ") || qsTr("Esperando IP"))
                }
            }
            Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.line }
            GridLayout {
                columns: 2
                columnSpacing: 18; rowSpacing: 8
                Layout.fillWidth: true
                enabled: form.usable && !Session.busy
                component Field: TextField {
                    Layout.fillWidth: true; Layout.preferredWidth: 220
                    implicitHeight: 42
                    selectByMouse: true
                    leftPadding: 12
                    background: Rectangle {
                        color: theme.base; radius: 8
                        border.color: parent.activeFocus ? theme.accent : theme.line
                    }
                }
                Label { text: Devices.ethernet ? qsTr("IP de la Raspberry Pi") : qsTr("IPv4 de la Raspberry Pi") }
                Label { text: qsTr("Usuario SSH") }
                Field {
                    id: host; objectName: "address"; placeholderText: qsTr("Dirección de la placa")
                    Accessible.name: qsTr("Dirección IP remota")
                    inputMethodHints: Devices.ethernet ? Qt.ImhNoPredictiveText : Qt.ImhFormattedNumbersOnly
                    maximumLength: Devices.ethernet ? 64 : 15
                }
                Field { id: user; objectName: "login"; placeholderText: qsTr("Tu usuario"); Accessible.name: qsTr("Usuario SSH"); maximumLength: 64 }
                Label { text: qsTr("Contraseña"); Layout.topMargin: 8 }
                Item {}
                Field {
                    id: password; objectName: "secret"; echoMode: TextInput.Password
                    enabled: !agent.checked
                    placeholderText: agent.checked ? qsTr("No necesaria") : qsTr("Solo para esta sesión")
                    Accessible.name: qsTr("Contraseña SSH")
                    onAccepted: form.connectToPi(false)
                }
                CheckBox {
                    id: agent; text: qsTr("Usar clave de ssh-agent")
                    onToggled: password.clear()
                }
            }
            Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap; textFormat: Text.PlainText
                color: theme.muted
                text: !form.usable ? (Devices.ethernet ? qsTr("Comprueba el cable y activa una dirección de enlace local en el PC.")
                                                       : qsTr("Espera a que el enlace USB reciba una IPv4.")) :
                      form.nic.peers.length ? qsTr("IP candidatas: %1. Comprueba el destino antes de conectar.").arg(form.nic.peers.join(", ")) :
                      Devices.ethernet ? qsTr("Escribe la IPv4 o IPv6 de enlace local (fe80::…) de la Pi, no la del PC.") :
                      qsTr("Indica la IP asignada por DHCP a la Pi, no la IP local.")
            }
            RowLayout {
                spacing: 12
                ActionButton {
                    objectName: "probe"; symbol: "lock"; text: qsTr("Probar SSH")
                    visible: !Session.busy
                    enabled: form.valid
                    onClicked: form.connectToPi(false)
                }
                ActionButton {
                    symbol: "desktop"; text: qsTr("Abrir escritorio"); primary: true
                    visible: !Session.busy
                    enabled: form.valid
                    onClicked: form.connectToPi(true)
                }
                ActionButton {
                    symbol: "close"; text: Session.state === Session.Connected ? qsTr("Desconectar") : qsTr("Cancelar")
                    visible: Session.busy
                    onClicked: Session.cancel()
                }
            }
            Label {
                visible: !!Session.message
                Layout.fillWidth: true
                text: Session.message; wrapMode: Text.Wrap; textFormat: Text.PlainText
                lineHeight: 1.25
                color: Session.state === Session.Error || Session.state === Session.SetupRequired ? theme.warning : theme.accent
            }
        }
    }
}
