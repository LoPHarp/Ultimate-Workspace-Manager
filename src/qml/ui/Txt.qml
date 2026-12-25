import QtQuick

Text {
    property int size: 14
    property bool bold: false
    property bool dim: false
    property bool mono: false
    property bool head: false

    color: dim ? Theme.muted : Theme.text
    textFormat: Text.PlainText
    verticalAlignment: Text.AlignVCenter
    font.family: head ? Theme.display : mono ? Theme.mono : Theme.sans
    font.pixelSize: size
    font.weight: bold ? Font.DemiBold : Font.Normal
}
