import QtQuick
import Uwm.Core

// Notepad over everything. Esc hides it, the text is already saved.
Window {
    id: pad
    width: App.option("scratchW", 620)
    height: App.option("scratchH", 380)
    minimumWidth: 380; minimumHeight: 220
    transientParent: null
    flags: Qt.Tool | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint
    color: "transparent"
    title: Theme.t("Блокнот")

    function toggle() {
        if (visible && active) hideAway(); else reveal()
    }
    function reveal() {
        if (!visible) {
            const s = App.screenAtCursor()
            x = s.x + (s.width - width) / 2
            y = s.y + s.height * 0.2
            box.opacity = 0; box.scale = 0.97
            show()
            come.restart()
        }
        App.activate(pad)
        edit.editor.forceActiveFocus()
        edit.editor.cursorPosition = edit.editor.length
    }
    function hideAway() { App.scratch.flush(); App.setOption("scratchW", width); App.setOption("scratchH", height); hide() }
    Connections { target: App; function onToggleScratch() { pad.toggle() } function onShowScratch() { pad.reveal() } }
    ParallelAnimation { id: come; NumberAnimation { target: box; property: "opacity"; to: 1; duration: Theme.quick } NumberAnimation { target: box; property: "scale"; to: 1; duration: Theme.calm; easing.type: Easing.OutCubic } }

    Rectangle {
        id: box
        anchors.fill: parent
        radius: 13
        color: Qt.rgba(0.05, 0.055, 0.095, App.scratch.glass)
        border.color: Theme.fade(Theme.accent, 0.8)
        Rectangle { x: 14; y: 0; width: parent.width - 28; height: 2; gradient: Gradient { orientation: Gradient.Horizontal; GradientStop { position: 0; color: "transparent" } GradientStop { position: 0.4; color: Theme.accentText } GradientStop { position: 1; color: "transparent" } } }
        Item {
            id: head
            width: parent.width; height: 42
            MouseArea { anchors.fill: parent; onPressed: pad.startSystemMove() }
            Row {
                x: 14; height: parent.height; spacing: 9
                Icon { name: "note-pencil"; size: 18; color: Theme.accentText; anchors.verticalCenter: parent.verticalCenter }
                Txt { text: (App.scratch.notes.find(n => n.id === App.scratch.currentId) || {}).title || Theme.t("Блокнот"); bold: true; height: parent.height; width: pad.width - 220; elide: Text.ElideRight }
            }
            Row {
                anchors.right: parent.right; anchors.rightMargin: 7; anchors.verticalCenter: parent.verticalCenter
                IconBtn { ico: "caret-left"; hint: Theme.t("Предыдущая заметка"); onClicked: pad.step(1) }
                IconBtn { ico: "caret-right"; hint: Theme.t("Следующая заметка"); onClicked: pad.step(-1) }
                IconBtn { ico: "plus"; hint: Theme.t("Новая заметка"); onClicked: { App.scratch.create(); edit.editor.forceActiveFocus() } }
                IconBtn { ico: "x"; hint: "Esc"; onClicked: pad.hideAway() }
            }
        }
        CodeArea {
            id: edit
            x: 8; y: 40; width: parent.width - 16; height: parent.height - 72
            color: "transparent"; border.color: "transparent"
            wrap: true; mono: false; mode: "note"; size: App.scratch.fontSize
            placeholder: Theme.t("Пишите. Esc спрячет, текст сохранится.")
            text: App.scratch.text
            onEdited: App.scratch.text = text
            editor.Keys.onEscapePressed: pad.hideAway()
            Connections { target: App.scratch; function onTextChanged() { if (edit.text !== App.scratch.text) { const p = edit.editor.cursorPosition; edit.text = App.scratch.text; edit.editor.cursorPosition = Math.min(p, edit.editor.length) } } }
        }
        Row {
            x: 18; anchors.bottom: parent.bottom; anchors.bottomMargin: 8; spacing: 16
            Txt { text: Theme.t("Esc спрячет"); dim: true; size: 12 }
            Txt { text: Theme.n(App.scratch.text.length, "%1 знак", "%1 знака", "%1 знаков"); dim: true; size: 12 }
        }
        Icon { name: "notches"; size: 16; color: Theme.muted; anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.margins: 6
            MouseArea { anchors.fill: parent; anchors.margins: -5; cursorShape: Qt.SizeFDiagCursor; onPressed: pad.startSystemResize(Qt.RightEdge | Qt.BottomEdge) } }
    }
    function step(d) {
        const l = App.scratch.notes, i = l.findIndex(n => n.id === App.scratch.currentId)
        if (l.length > 1) App.scratch.currentId = l[(i + d + l.length) % l.length].id
    }
    Shortcut { sequences: ["Esc"]; onActivated: pad.hideAway() }
}
