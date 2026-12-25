import QtQuick
import QtQuick.Controls.Basic

Button {
    id: b
    property string ico
    property string kind: "normal"   // primary | normal | ghost | danger
    property bool small: false
    property bool mono: false
    property string hint
    readonly property color tint: kind === "danger" ? Theme.bad : Theme.accent

    implicitHeight: small ? 30 : 36
    leftPadding: small ? 10 : 14
    rightPadding: leftPadding
    spacing: 7
    focusPolicy: Qt.TabFocus
    HoverHandler { cursorShape: Qt.PointingHandCursor }

    contentItem: Item {
        implicitWidth: line.implicitWidth
        Row {
            id: line
            anchors.centerIn: parent
            spacing: b.spacing
            Icon {
                visible: b.ico !== ""
                name: b.ico || "x"; size: b.small ? 15 : 17
                anchors.verticalCenter: parent.verticalCenter
                color: label.color
            }
            Txt {
                id: label
                visible: b.text !== ""
                text: b.text
                size: b.mono ? 12 : b.small ? 13 : 14
                bold: b.kind === "primary"
                mono: b.mono
                anchors.verticalCenter: parent.verticalCenter
                color: !b.enabled ? "#8b93b8" : b.kind === "primary" ? "#0a0b14" : b.kind === "danger" ? "#ff8a98" : Theme.text
            }
        }
    }
    background: Rectangle {
        radius: 7
        color: !b.enabled ? (b.kind === "ghost" ? "transparent" : "#141726") : b.kind === "primary" ? (b.down ? Qt.darker(b.tint, 1.15) : b.hovered ? Qt.lighter(b.tint, 1.32) : Qt.lighter(b.tint, 1.16))
             : b.kind === "ghost" ? (b.hovered ? Theme.fade(Theme.text, 0.07) : "transparent")
             : b.down ? Theme.fade(b.tint, 0.30) : b.hovered ? Theme.fade(b.tint, 0.20) : b.kind === "danger" ? Theme.fade(b.tint, 0.10) : Theme.panelAlt
        border.width: b.visualFocus ? 2 : !b.enabled && b.kind !== "ghost" || b.kind === "normal" || b.kind === "danger" ? 1 : 0
        border.color: b.visualFocus ? Theme.accentText : b.hovered ? Theme.fade(b.tint, 0.65) : b.kind === "danger" ? Theme.fade(b.tint, 0.4) : Theme.line
        Behavior on color { ColorAnimation { duration: Theme.quick } }
    }
    Tip { text: b.hint; shown: b.hovered && b.hint !== "" }
}
