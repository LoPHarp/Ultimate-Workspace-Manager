import QtQuick
import Uwm.Core

// Frozen screen: draw a frame around the text to read.
Window {
    id: w
    transientParent: null
    flags: Qt.Window | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint
    color: "black"
    title: Theme.t("Текст с экрана")
    property bool alone: false     // the main window is hidden: the answer goes to the notepad, not to it
    property bool waiting: false
    property point from
    property rect sel: Qt.rect(0, 0, 0, 0)
    Connections {
        target: App.ocr
        function onSelectRequested(url) {
            const s = App.screenAtCursor()
            shot.source = url
            w.sel = Qt.rect(0, 0, 0, 0)
            w.x = s.x; w.y = s.y; w.width = s.width; w.height = s.height
            w.showFullScreen()
            App.activate(w)
        }
        function onResultChanged() { if (w.waiting && App.ocr.text) Qt.callLater(App.run, "note"); w.waiting = false }
    }
    Shortcut { sequences: ["Esc"]; onActivated: w.close() }
    Image { id: shot; anchors.fill: parent; cache: false }
    // the shade around the frame
    component Shade: Rectangle { color: "#9a05060d" }
    Shade { width: w.width; height: w.sel.y }
    Shade { y: w.sel.y + w.sel.height; width: w.width; height: w.height - y }
    Shade { y: w.sel.y; width: w.sel.x; height: w.sel.height }
    Shade { x: w.sel.x + w.sel.width; y: w.sel.y; width: w.width - x; height: w.sel.height }
    Rectangle { visible: w.sel.width > 0; x: w.sel.x - 1; y: w.sel.y - 1; width: w.sel.width + 2; height: w.sel.height + 2; color: "transparent"; border.color: Theme.accentText; border.width: 2 }
    Rectangle {
        visible: w.sel.width === 0
        anchors.horizontalCenter: parent.horizontalCenter; y: 60; width: hint.implicitWidth + 60; height: 50; radius: 25; color: "#ee0c0e18"; border.color: Theme.accent
        Txt { id: hint; anchors.centerIn: parent; text: Theme.t("Обведите текст мышкой, Esc отменит"); size: 16 }
    }
    MouseArea {
        anchors.fill: parent; cursorShape: Qt.CrossCursor
        onPressed: m => { w.from = Qt.point(m.x, m.y); w.sel = Qt.rect(m.x, m.y, 0, 0) }
        onPositionChanged: m => w.sel = Qt.rect(Math.min(m.x, w.from.x), Math.min(m.y, w.from.y), Math.abs(m.x - w.from.x), Math.abs(m.y - w.from.y))
        onReleased: {
            if (w.sel.width < 12 || w.sel.height < 8) { w.sel = Qt.rect(0, 0, 0, 0); return }
            App.ocr.crop(w.sel.x / w.width, w.sel.y / w.height, w.sel.width / w.width, w.sel.height / w.height)
            w.close()
            if (w.alone && App.ocr.toScratch) w.waiting = true
            else App.run("page:ocr")
        }
    }
}
