import QtQuick
import Uwm.Core

// A short sign in the middle of the screen when the profile was switched from outside.
Window {
    id: osd
    property bool mainVisible: false
    property var info: ({})
    width: 420; height: 128
    x: Screen.virtualX + (Screen.width - width) / 2
    y: Screen.virtualY + Screen.height * 0.72
    transientParent: null
    flags: Qt.ToolTip | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.WindowDoesNotAcceptFocus | Qt.WindowTransparentForInput
    color: "transparent"
    Connections { target: App.profiles; function onSwitched(p) { if (!osd.mainVisible) { osd.info = p; osd.show(); away.restart() } } }
    Timer { id: away; interval: 2200; onTriggered: osd.hide() }
    Rectangle {
        anchors.fill: parent; radius: 18; color: "#f00c0e18"
        border.color: osd.info.color || Theme.accent
        Rectangle { x: 26; width: 70; height: 70; radius: 35; anchors.verticalCenter: parent.verticalCenter; color: Theme.fade(Qt.color(osd.info.color || "#7d7bff"), 0.2); border.color: osd.info.color || Theme.accent; Icon { anchors.centerIn: parent; name: osd.info.icon || "user-switch"; size: 36; color: Qt.lighter(osd.info.color || "#7d7bff", 1.3) } }
        Column { x: 118; anchors.verticalCenter: parent.verticalCenter; spacing: 2; Txt { text: Theme.t("Профиль"); dim: true } Txt { text: Theme.t(osd.info.name || ""); head: true; size: 32; color: "#ffffff" } }
    }
}
