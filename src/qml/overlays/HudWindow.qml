import QtQuick
import Uwm.Core

// Answer about the selected code, next to the cursor.
Window {
    id: hud
    width: 480
    height: Math.min(560, col.height + 74)
    transientParent: null
    flags: Qt.Tool | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint
    color: "transparent"
    title: Theme.t("Подсказка по коду")

    Connections {
        target: App.hud
        function onShowRequested() {
            const s = App.screenAtCursor(), c = App.cursor()
            hud.x = Math.min(Math.max(s.x + 8, c.x + 18), s.x + s.width - hud.width - 8)
            hud.y = Math.min(Math.max(s.y + 8, c.y + 18), s.y + s.height - hud.height - 8)
            hud.show()
            App.activate(hud)
        }
    }
    onActiveChanged: if (!active && !pin.on) hud.hide()
    Shortcut { sequences: ["Esc"]; onActivated: hud.hide() }

    Rectangle {
        anchors.fill: parent; radius: 13
        color: "#f20c0e18"; border.color: Theme.fade(Theme.accent, 0.8)
        MouseArea { width: parent.width; height: 44; onPressed: hud.startSystemMove() }
        Row {
            x: 14; height: 44; spacing: 9
            Icon { name: "code"; size: 18; color: Theme.accentText; anchors.verticalCenter: parent.verticalCenter }
            Txt { text: App.hud.source.trim().split("\n")[0]; mono: true; size: 13; width: 340; elide: Text.ElideRight; height: parent.height }
        }
        Row {
            anchors.right: parent.right; anchors.rightMargin: 6; y: 6
            IconBtn { id: pin; ico: "push-pin"; hint: Theme.t("Не прятать"); onClicked: on = !on }
            IconBtn { ico: "x"; hint: "Esc"; onClicked: hud.hide() }
        }
        Flickable {
            x: 12; y: 48; width: parent.width - 24; height: parent.height - 60
            contentHeight: col.height; clip: true; boundsBehavior: Flickable.StopAtBounds
            Column { id: col; width: parent.width; spacing: 10; Repeater { model: App.hud.cards; HudCard { required property var modelData; info: modelData; width: col.width } } }
        }
    }
}
