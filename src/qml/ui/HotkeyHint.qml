import QtQuick
import Uwm.Core

// Shows the global shortcut of an action and leads to the settings.
Row {
    id: h
    property string action
    property string text
    readonly property var info: App.hotkeys.find(k => k.id === action) || {}
    spacing: 8
    Txt { text: h.text; dim: true; size: 13; anchors.verticalCenter: parent.verticalCenter; visible: text !== "" }
    Keycaps { keys: h.info.keys || ""; anchors.verticalCenter: parent.verticalCenter }
    Icon { visible: !!h.info.error; name: "warning"; size: 16; color: Theme.warn; anchors.verticalCenter: parent.verticalCenter
        HoverHandler { id: hov } Tip { text: h.info.error || ""; shown: hov.hovered } }
}
