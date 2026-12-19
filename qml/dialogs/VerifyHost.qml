import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import PiLink
import "../components"

Dialog {
    id: dialog
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: 560
    modal: true
    padding: 24
    visible: Session.state === Session.HostVerificationRequired
    closePolicy: Popup.NoAutoClose
    background: Panel { border.color: theme.accent }
    contentItem: ColumnLayout {
        spacing: 18
        Label { text: qsTr("Verifica la identidad SSH"); font.pixelSize: 21; font.bold: true }
        Label {
            Layout.fillWidth: true; wrapMode: Text.Wrap; textFormat: Text.PlainText
            text: qsTr("Primera conexión a %1. Compara esta huella con la de la Raspberry Pi por un medio de confianza. Al aceptar se guardará la clave pública en known_hosts.").arg(Session.target)
        }
        TextEdit {
            Layout.fillWidth: true
            text: Session.fingerprint; readOnly: true; selectByMouse: true
            font.family: "monospace"; font.pixelSize: 14; color: theme.accent
            wrapMode: TextEdit.WrapAnywhere
        }
        RowLayout {
            ActionButton { text: qsTr("Cancelar"); onClicked: Session.cancel() }
            Item { Layout.fillWidth: true }
            ActionButton { text: qsTr("La huella coincide"); primary: true; onClicked: Session.acceptHost() }
        }
    }
}
