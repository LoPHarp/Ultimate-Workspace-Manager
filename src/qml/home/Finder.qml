import QtQuick
import QtQuick.Controls.Basic
import Uwm.Core

Popup {
    id: pal
    signal go(string id)
    parent: Overlay.overlay
    x: (parent.width - width) / 2
    y: 84
    width: 620
    height: Math.min(520, 70 + Math.max(1, found.length) * 46 + 12)
    padding: 0
    modal: true
    focus: true
    Overlay.modal: Rectangle { color: "#99060710" }
    enter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.quick } NumberAnimation { property: "y"; from: 70; to: 84; duration: Theme.calm; easing.type: Easing.OutCubic } }
    exit: Transition { NumberAnimation { property: "opacity"; to: 0; duration: Theme.quick } }
    onOpened: { query.text = ""; query.forceActiveFocus() }

    readonly property var all: App.modules.map(m => ({ page: m.id, icon: m.icon, title: m.title, hint: m.hint, keys: "" }))
        .concat([{ page: "home", icon: "circuitry", title: Theme.t("Пульт"), hint: Theme.t("Главный экран"), keys: "" }, { page: "settings", icon: "gear", title: Theme.t("Настройки"), hint: Theme.t("Горячие клавиши, язык, автозапуск"), keys: "Ctrl+," }])
        .concat(App.actions.map(a => ({ action: a.id, icon: a.icon, title: a.title, hint: Theme.t("Действие"), keys: a.keys })))
    readonly property var found: {
        const q = query.text.trim().toLowerCase()
        const sum = q.length > 1 ? App.calc.evaluate(query.text) : null
        const list = !q ? all : all.map(i => ({ i, s: i.title.toLowerCase().startsWith(q) ? 0 : i.title.toLowerCase().includes(q) ? 1 : i.hint.toLowerCase().includes(q) ? 2 : 9 })).filter(x => x.s < 9).sort((a, b) => a.s - b.s).map(x => x.i)
        return sum && sum.ok && /\d/.test(q) ? [{ value: sum.text, icon: "calculator", title: sum.text, hint: Theme.t("Enter скопирует ответ"), keys: "" }].concat(list) : list
    }
    function choose(i) {
        if (!i) return
        pal.close()
        if (i.value) App.copy(i.value)
        else if (i.page) pal.go(i.page)
        else App.run(i.action)
    }

    background: Rectangle { color: "#12141f"; radius: 13; border.color: Theme.accentLine }
    contentItem: Item {
        Field {
            id: query
            x: 14; y: 14; width: parent.width - 28; height: 44
            ico: "magnifying-glass"
            font.pixelSize: 16
            placeholderText: Theme.t("Модуль, действие или пример: 150 usd in uah")
            onTextChanged: list.currentIndex = 0
            Keys.onDownPressed: list.incrementCurrentIndex()
            Keys.onUpPressed: list.decrementCurrentIndex()
            Keys.onReturnPressed: pal.choose(pal.found[list.currentIndex])
            Keys.onEscapePressed: pal.close()
        }
        Rows {
            id: list
            x: 8; y: 68; width: parent.width - 16; height: parent.height - y - 8
            model: pal.found
            highlightMoveDuration: 0
            reuseItems: false
            delegate: Rectangle {
                required property var modelData
                required property int index
                width: list.width; height: 46; radius: 8
                color: list.currentIndex === index ? Theme.accentSoft : "transparent"
                Icon { x: 12; name: modelData.icon; size: 20; color: Theme.accentText; anchors.verticalCenter: parent.verticalCenter }
                Column {
                    x: 46; anchors.verticalCenter: parent.verticalCenter
                    Txt { text: modelData.title; bold: !!modelData.value; size: modelData.value ? 17 : 14 }
                    Txt { text: modelData.hint; dim: true; size: 12 }
                }
                Keycaps { keys: modelData.keys; anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter }
                HoverHandler { onHoveredChanged: if (hovered) list.currentIndex = index; cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: pal.choose(modelData) }
            }
            Txt { visible: pal.found.length === 0; anchors.centerIn: parent; dim: true; text: Theme.t("Ничего не нашлось") }
        }
    }
}
