import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import PiLink
import "../components"

ColumnLayout {
    spacing: 12
    onVisibleChanged: {
        if (visible) surface.forceActiveFocus()
        else surface.releaseInput()
    }
    RowLayout {
        Label { text: Session.target; textFormat: Text.PlainText; elide: Text.ElideRight; Layout.fillWidth: true }
        Label {
            text: surface.resolution.width > 0 ? surface.resolution.width + " × " + surface.resolution.height : ""
            color: theme.muted; Layout.rightMargin: 8
        }
        ActionButton {
            symbol: "expand"; hint: qsTr("Pantalla completa (F11)")
            onClicked: root.toggleFullScreen()
        }
        ActionButton { text: qsTr("Desconectar"); symbol: "close"; onClicked: Session.cancel() }
    }
    RemoteDisplay {
        id: surface
        Layout.fillHeight: true; Layout.fillWidth: true
        display: Session.display
        Accessible.name: qsTr("Escritorio remoto")
        Connections {
            target: root
            function onActiveChanged() { if (!root.active) surface.releaseInput() }
        }
    }
}
