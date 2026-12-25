import QtQuick
import QtQuick.Controls.Basic

Button {
    id: b
    property string ico
    property string hint
    property int size: 32
    property color tint: Theme.muted
    property bool on: false

    implicitWidth: size
    implicitHeight: size
    padding: 0
    focusPolicy: Qt.TabFocus
    opacity: enabled ? 1 : 0.4
    HoverHandler { cursorShape: Qt.PointingHandCursor }
    Accessible.name: hint
    contentItem: Item {
        Icon {
            anchors.centerIn: parent
            name: b.ico
            size: Math.round(b.size * 0.56)
            filled: b.on
            color: b.on ? Theme.accentText : b.hovered ? Theme.text : b.tint
        }
    }
    background: Rectangle {
        radius: 7
        color: b.on ? Theme.accentSoft : b.hovered ? Theme.fade(Theme.text, 0.09) : "transparent"
        border.width: b.visualFocus ? 2 : 0
        border.color: Theme.accentText
    }
    Tip { text: b.hint; shown: b.hovered && b.hint !== "" }
}
