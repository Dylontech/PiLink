import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import PiLink
import "../components"

Panel {
    id: form
    readonly property var nic: Devices.devices[Devices.ethernet ? 0 : interfaces.currentIndex] || null
    property string previousInterface: ""
    property bool hadLink: false
    property bool editedHost: false
    readonly property bool allowIpv6: !!Devices.ethernet || !!(nic && nic.allowIpv6)
    readonly property bool usable: !!nic && nic.running && nic.locals.length > 0
    readonly property bool valid: usable && !!host.text && !!user.text && (agent.checked || !!password.text)
    function connectToPi(desktop) {
        if (!valid || Session.busy) return
        Session.start(nic.name, host.text.trim(), user.text.trim(), agent.checked ? "" : password.text, desktop, desktop && launch.checked)
        password.clear()
    }
    onNicChanged: {
        const name = nic ? nic.name : ""
        const running = !!nic && nic.running
        const changedPort = previousInterface !== name
        if (changedPort || (hadLink && !running)) {
            password.clear()
            launch.checked = false
        }
        if (changedPort) {
            editedHost = false
            host.clear()
        }
        // A refresh of the same port must not redirect a pending login.
        if (!editedHost && !password.text && !Session.busy)
            host.text = running ? nic.suggestion : ""
        previousInterface = name
        hadLink = running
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
                          + "  ·  " + (!form.nic.running ? qsTr("Sin enlace") : form.nic.locals.length
                              ? qsTr("IP del PC: %1").arg(form.nic.locals.join(", ")) : qsTr("Esperando IP del PC"))
                }
            }
            Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.line }
            GridLayout {
                columns: 2
                columnSpacing: 18; rowSpacing: 8
                Layout.fillWidth: true
                enabled: !Session.busy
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
                Label { text: form.allowIpv6 ? qsTr("IP de la Raspberry Pi") : qsTr("IPv4 de la Raspberry Pi") }
                Label { text: qsTr("Usuario SSH") }
                Field {
                    id: host; objectName: "address"; placeholderText: qsTr("Dirección de la placa")
                    Accessible.name: qsTr("Dirección IP remota")
                    inputMethodHints: form.allowIpv6 ? Qt.ImhNoPredictiveText : Qt.ImhFormattedNumbersOnly
                    maximumLength: 64
                    onTextEdited: form.editedHost = true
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
            CheckBox {
                id: launch; objectName: "launchWayVnc"
                enabled: !Session.busy
                text: qsTr("Iniciar WayVNC si está apagado (solo esta sesión)")
            }
            Label {
                visible: launch.checked
                Layout.fillWidth: true; wrapMode: Text.Wrap
                color: theme.muted
                text: qsTr("Solo para una Pi de uso personal. El escritorio se comparte por SSH, pero otros procesos de la Pi podrán acceder a 127.0.0.1:5900 sin contraseña VNC.")
            }
            ComboBox {
                id: candidates
                objectName: "ipCandidates"
                Layout.fillWidth: true
                enabled: !Session.busy
                model: form.usable ? form.nic.peers : []
                visible: count > 1 || (count === 1 && host.text !== model[0])
                displayText: count === 1 ? qsTr("Usar la IP sugerida: %1").arg(model[0])
                                         : qsTr("Elegir entre %1 direcciones del enlace").arg(count)
                onActivated: index => {
                    const ip = textAt(index)
                    if (host.text && host.text !== ip) password.clear()
                    form.editedHost = true
                    host.text = ip
                }
            }
            Label {
                objectName: "discoveryStatus"
                visible: !candidates.visible
                Layout.fillWidth: true
                wrapMode: Text.Wrap; textFormat: Text.PlainText
                color: form.nic && form.nic.txErrors ? theme.warning : theme.muted
                text: !form.nic || !form.nic.running ? qsTr("Sin enlace. Comprueba el cable. Puedes escribir los datos mientras se conecta.") :
                      form.nic.txErrors ? qsTr("Sin IP de la Pi. El puerto %1 registró errores de transmisión. Revisa el cable de datos y la alimentación de la placa.").arg(form.nic.name) :
                      !form.usable ? (Devices.ethernet ? qsTr("El PC aún no tiene IP en %1. Para un cable directo activa un perfil de enlace local. Puedes escribir los datos mientras tanto.").arg(form.nic.name)
                                                       : qsTr("El PC aún no tiene IP en %1. Comprueba que la conexión USB esté activa en el PC.").arg(form.nic.name)) :
                      form.nic.peers.length ? qsTr("IP sugerida para este enlace. Comprueba la huella SSH antes de aceptar.") :
                      form.allowIpv6 ? qsTr("Sin IP detectada. PiLink seguirá buscando. También puedes escribir la IPv4 o IPv6 local de la Pi.") :
                      qsTr("Sin IP detectada. PiLink seguirá buscando. También puedes escribir la IPv4 de la Pi.")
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
                    objectName: "openDesktop"; symbol: "desktop"; text: qsTr("Abrir escritorio"); primary: true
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
