import QtQuick
import QtQuick.Layouts
import Uwm.Core

// Frame of a module page: name, what it is for, what is going on now.
Item {
    id: sheet
    property string moduleId
    readonly property var info: App.modules.find(m => m.id === moduleId) || {}
    readonly property var module: info.module || null
    default property alias content: body.data
    property alias actions: tools.data
    onEnabledChanged: if (enabled) heading.scramble()
    Connections { target: App.profiles; function onSwitched(p) { if (sheet.enabled) heading.scramble() } }

    Item {
        id: head
        x: 26; y: 18
        width: parent.width - 52
        height: 58
        Rectangle {
            id: badge
            width: 46; height: 46; radius: 12
            anchors.verticalCenter: parent.verticalCenter
            color: Theme.accentSoft
            border.color: Theme.accentLine
            Icon { anchors.centerIn: parent; name: sheet.info.icon || "x"; size: 25; color: Theme.accentText }
        }
        Column {
            anchors.left: badge.right; anchors.leftMargin: 14
            anchors.verticalCenter: parent.verticalCenter
            anchors.right: tools.left; anchors.rightMargin: 16
            spacing: 1
            Cipher { id: heading; value: sheet.info.title || ""; head: true; size: 23 }
            Row {
                spacing: 7
                Lamp { state_: sheet.module ? sheet.module.lamp : "off"; busy: sheet.module ? sheet.module.busy : false; anchors.verticalCenter: parent.verticalCenter }
                Txt { text: sheet.module ? sheet.module.line : ""; dim: true; size: 13; anchors.verticalCenter: parent.verticalCenter }
            }
        }
        Row { id: tools; anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; spacing: 8 }
    }
    Item {
        id: body
        x: 26; y: head.y + head.height + 14
        width: parent.width - 52
        height: parent.height - y - 22
    }
}
