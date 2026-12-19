import QtQuick
import QtQuick.Controls.impl

IconImage {
    property string glyph
    property int size: 20
    source: glyph ? "qrc:/resources/icons/" + glyph + ".svg" : ""
    sourceSize: Qt.size(size, size)
    width: size
    height: size
    color: theme.muted
}
