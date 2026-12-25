import QtQuick
import Uwm.Core

Text {
    property string name
    property int size: 18
    property bool filled: false

    text: App.glyph(name)
    color: Theme.text
    font.family: filled ? "Phosphor-Fill" : "Phosphor"
    font.pixelSize: size
    width: size
    height: size
    horizontalAlignment: Text.AlignHCenter
    verticalAlignment: Text.AlignVCenter
    textFormat: Text.PlainText
}
