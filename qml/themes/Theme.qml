import QtQuick

QtObject {
    property bool light: false
    readonly property color base: light ? "#f4f7fa" : "#0e1218"
    readonly property color panel: light ? "#ffffff" : "#151b23"
    readonly property color line: light ? "#dce4e9" : "#29313d"
    readonly property color text: light ? "#122431" : "#f0f5fa"
    readonly property color muted: light ? "#526575" : "#9caaba"
    readonly property color accent: light ? "#006853" : "#53dfb7"
    readonly property color tint: light ? "#ddf6ef" : "#193832"
    readonly property color hover: light ? "#e8eef4" : "#212a36"
    readonly property color warning: light ? "#9b4600" : "#ffb37b"
    readonly property int gap: 16
    readonly property int radius: 14
    readonly property int body: 14
    readonly property int title: 27
}
