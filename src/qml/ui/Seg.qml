import QtQuick

// A few choices in one strip. options: [{id, text, ico}]
Rectangle {
    id: s
    property var options: []
    property var value
    property bool small: false
    signal picked(var id)

    implicitWidth: row.implicitWidth + 6
    implicitHeight: small ? 30 : 36
    radius: 8
    color: "#0c0e18"
    border.color: Theme.line

    Row {
        id: row
        x: 3; y: 3
        height: parent.height - 6
        spacing: 2
        Repeater {
            model: s.options
            Rectangle {
                id: cell
                required property var modelData
                readonly property bool on: s.value === modelData.id
                width: inner.implicitWidth + (s.small ? 18 : 24)
                height: row.height
                radius: 6
                color: on ? Theme.accentSoft : area.containsMouse ? Theme.fade(Theme.text, 0.06) : "transparent"
                border.width: activeFocus ? 2 : on ? 1 : 0
                border.color: activeFocus ? Theme.accentText : Theme.accentLine
                activeFocusOnTab: true
                Keys.onSpacePressed: s.picked(modelData.id)
                Keys.onReturnPressed: s.picked(modelData.id)
                Row {
                    id: inner
                    anchors.centerIn: parent
                    spacing: 6
                    Icon { visible: !!cell.modelData.ico; name: cell.modelData.ico || "x"; size: 15; color: t.color; filled: cell.on; anchors.verticalCenter: parent.verticalCenter }
                    Txt { id: t; visible: !!cell.modelData.text; text: cell.modelData.text || ""; size: s.small ? 13 : 14; color: cell.on ? "#ffffff" : Theme.muted; anchors.verticalCenter: parent.verticalCenter }
                }
                MouseArea { id: area; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: s.picked(cell.modelData.id) }
            }
        }
    }
}
