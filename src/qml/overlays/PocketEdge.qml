import QtQuick
import Uwm.Core

// A thin line at the edge of the screen. Bring a file to it and the shelf slides out.
Window {
    id: edge
    property bool open: false
    readonly property bool toLeft: App.pocket.side === "left"
    readonly property rect area: Qt.rect(Screen.virtualX, Screen.virtualY, Screen.width, Screen.height)
    readonly property int shelf: 258
    visible: App.pocket.edge || open
    transientParent: null
    flags: Qt.Tool | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | (open ? 0 : Qt.WindowDoesNotAcceptFocus)
    color: "transparent"
    title: Theme.t("Карман")

    Connections { target: App; function onTogglePocket() { edge.open = !edge.open; if (edge.open) hold.stop() } }
    Timer { id: hold; interval: 900; onTriggered: if (!drop.containsDrag && !inside.hovered) edge.open = false }
    // By hand, not by bindings: the window manager answers with sizes of its own and breaks them.
    function place() {
        width = open ? shelf : 5
        height = open ? Math.min(560, area.height * 0.66) : area.height * 0.34
        x = toLeft ? area.x : area.x + area.width - width
        y = area.y + (area.height - height) / 2
    }
    onAreaChanged: place()
    onToLeftChanged: place()
    onOpenChanged: { place(); if (open) slide.restart() }
    Component.onCompleted: place()

    DropCopy {
        id: drop
        anchors.fill: parent
        onEntered: { edge.open = true; hold.stop() }
        onExited: hold.restart()
        onDropped: d => { if (d.hasUrls) App.pocket.add(d.urls); else if (d.hasText) App.pocket.addText(d.text); hold.interval = 1600; hold.restart() }
    }
    Rectangle {
        visible: !edge.open
        anchors.fill: parent; radius: 2.5
        color: stripe.hovered ? Theme.accentText : Theme.fade(Theme.accent, App.pocket.items.length ? 0.75 : 0.35)
        HoverHandler { id: stripe; cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: edge.open = true }
    }
    Rectangle {
        id: box
        visible: edge.open
        width: parent.width; height: parent.height
        radius: 14; color: "#f20c0e18"
        border.width: drop.containsDrag ? 2 : 1
        border.color: drop.containsDrag ? Theme.accentText : Theme.fade(Theme.accent, 0.7)
        NumberAnimation { id: slide; target: box; property: "x"; from: edge.toLeft ? -edge.shelf : edge.shelf; to: 0; duration: Theme.calm; easing.type: Easing.OutCubic }
        HoverHandler { id: inside; onHoveredChanged: hovered ? hold.stop() : hold.restart() }
        Row { x: 15; height: 46; spacing: 8; Icon { name: "tray-arrow-down"; size: 18; color: Theme.accentText; anchors.verticalCenter: parent.verticalCenter } Txt { text: drop.containsDrag ? Theme.t("Бросайте") : Theme.t("Карман"); bold: true; height: parent.height } }
        IconBtn { anchors.right: parent.right; anchors.rightMargin: 7; y: 7; ico: "x"; hint: Theme.t("Спрятать"); onClicked: edge.open = false }
        Rows {
            id: list
            x: 11; y: 48; width: parent.width - 22; height: parent.height - 60; spacing: 8
            model: App.pocket.items
            delegate: PocketItem { width: list.width; height: modelData.image ? 140 : 104 }
        }
        Txt { visible: !App.pocket.items.length; anchors.centerIn: parent; width: parent.width - 50; wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter; dim: true; text: Theme.t("Файлы, картинки и текст полежат здесь, пока не понадобятся.") }
    }
}
