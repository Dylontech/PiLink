import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Button {
    id: control
    property string symbol
    property bool primary: false
    property bool nav: false
    property bool selected: false
    property bool trailing: false
    property string hint
    readonly property color ink: primary ? "#08271e" : selected ? theme.accent : nav && !hovered ? theme.muted : theme.text
    implicitHeight: 41
    implicitWidth: contentItem.implicitWidth + 30
    horizontalPadding: 15
    opacity: enabled ? 1 : 0.52
    ToolTip.visible: hovered && hint.length > 0
    ToolTip.text: hint
    ToolTip.delay: 500
    Accessible.name: text || hint
    background: Rectangle {
        radius: 9
        border.color: control.visualFocus ? theme.accent : control.nav || control.primary ? "transparent" : theme.line
        border.width: control.visualFocus ? 2 : 1
        color: control.primary ? (control.hovered ? "#79edcb" : "#53dfb7") : control.selected ? theme.tint :
               control.hovered ? theme.hover : control.nav ? "transparent" : theme.panel
        Behavior on color { ColorAnimation { duration: 120 } }
        scale: control.down ? 0.97 : 1
    }
    contentItem: RowLayout {
        spacing: 10
        layoutDirection: control.trailing ? Qt.RightToLeft : Qt.LeftToRight
        Icon { glyph: control.symbol; visible: !!glyph; size: 18; color: control.ink }
        Text {
            visible: !!control.text
            text: control.text
            color: control.ink
            font.pixelSize: theme.body
            font.weight: control.primary || control.selected ? Font.DemiBold : Font.Medium
            Layout.fillWidth: control.nav || control.trailing
            elide: Text.ElideRight
        }
    }
}
