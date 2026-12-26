import QtQuick
import Uwm.Core

Item {
    id: row
    required property var modelData
    property var info: modelData
    property bool mirrored: false
    property int order: 0
    function cipher() { title.scramble() }
    readonly property var module: info.module
    signal opened()
    signal hover(bool on)
    activeFocusOnTab: true
    Keys.onReturnPressed: opened()
    Accessible.name: info.title
    Accessible.role: Accessible.Button

    Rectangle {
        anchors.fill: parent
        radius: 10
        color: area.containsMouse ? Qt.rgba(0.115, 0.13, 0.205, 0.94) : Qt.rgba(0.067, 0.075, 0.122, 0.80)
        border.width: row.activeFocus ? 2 : 1
        border.color: row.activeFocus ? Theme.accentText : area.containsMouse ? Theme.accentLine : Theme.line
        Behavior on color { ColorAnimation { duration: Theme.quick } }
    }
    Icon {
        id: pic
        x: row.mirrored ? 34 : 15
        name: row.info.icon; size: 25
        filled: area.containsMouse
        color: row.module.lamp === "off" ? Theme.muted : Theme.accentText
        anchors.verticalCenter: parent.verticalCenter
    }
    Column {
        anchors.left: pic.right; anchors.leftMargin: 13
        anchors.right: parent.right; anchors.rightMargin: row.mirrored ? 12 : 32
        anchors.verticalCenter: parent.verticalCenter
        spacing: 1
        Cipher { id: title; value: row.info.title; delay: row.order * 45; bold: true; size: 15; width: parent.width; elide: Text.ElideRight }
        Txt { text: row.module.line; dim: true; size: 13; width: parent.width; elide: Text.ElideRight }
    }
    Lamp {
        state_: row.module.lamp; busy: row.module.busy
        x: row.mirrored ? 9 : parent.width - width - 9
        anchors.verticalCenter: parent.verticalCenter
    }
    // socket of the wire
    Rectangle {
        width: 7; height: 7; radius: 3.5
        x: row.mirrored ? -3.5 : parent.width - 3.5
        anchors.verticalCenter: parent.verticalCenter
        color: Theme.bg
        border.width: 1.5
        border.color: row.module.lamp === "off" ? Theme.line : Theme.accentText
    }
    MouseArea { id: area; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onContainsMouseChanged: row.hover(containsMouse); onClicked: row.opened() }
    Tip { text: row.info.hint; shown: area.containsMouse; delay: 900 }
}
