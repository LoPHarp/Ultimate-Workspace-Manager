import QtQuick
import QtQuick.Controls.Basic

ToolTip {
    id: tip
    property bool shown: false
    visible: shown
    delay: 450
    padding: 8
    font.family: Theme.sans
    font.pixelSize: 13
    contentItem: Text {
        text: tip.text
        font: tip.font
        color: Theme.text
        wrapMode: Text.Wrap
        textFormat: Text.PlainText
    }
    background: Rectangle { color: "#20243a"; border.color: Theme.line; radius: 6 }
}
