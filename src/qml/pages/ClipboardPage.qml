import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Uwm.Core

Sheet {
    id: page
    moduleId: "clipboard"
    property var picked: []          // ids in the order of clicking
    property int current: -1
    property string source: ""
    property var opts: App.clipboard.presetOptions("light")
    property string separator: "\n"
    readonly property string result: picked.length > 1 ? App.clipboard.mergeText(picked, separator) : App.clipboard.preview(source, opts)

    function look(id) { current = id; source = App.clipboard.fullText(id); opts = App.clipboard.presetOptions(App.clipboard.guess(source)); preset.value = App.clipboard.guess(source) }
    function mark(id) { const l = picked.slice(), i = l.indexOf(id); i < 0 ? l.push(id) : l.splice(i, 1); picked = l }
    Connections { target: App.clipboard; function onItemsChanged() { page.picked = page.picked.filter(id => App.clipboard.items.some(x => x.id === id)); if (page.current < 0 && App.clipboard.items.length) page.look(App.clipboard.items[0].id) } }
    Component.onCompleted: if (App.clipboard.items.length) look(App.clipboard.items[0].id)

    actions: [
        HotkeyHint { action: "clean"; text: Theme.t("Почистить"); anchors.verticalCenter: parent.verticalCenter },
        HotkeyHint { action: "merge"; text: Theme.t("Склеить 3"); anchors.verticalCenter: parent.verticalCenter }
    ]
    readonly property var icons: ({ secret: "key", link: "link", code: "code", text: "text-align-left" })

    Panel {
        id: left
        width: Math.round(parent.width * 0.46); height: parent.height
        title: Theme.t("История"); ico: "clock-counter-clockwise"
        actions: [
            Toggle { text: Theme.t("Следить"); checked: App.clipboard.watching; onToggled: App.clipboard.watching = checked; anchors.verticalCenter: parent.verticalCenter },
            Item { width: 6; height: 1 },
            IconBtn { ico: "broom"; hint: Theme.t("Очистить историю, закреплённое останется"); onClicked: App.clipboard.clear() }
        ]
        Item {
            anchors.fill: parent
            Empty { visible: !App.clipboard.items.length; ico: "clipboard-text"; title: Theme.t("Пока пусто"); hint: Theme.t("Скопируйте что-нибудь в любой программе, и оно появится здесь.") }
            Rows {
                id: items
                width: parent.width; height: parent.height - 76; spacing: 3
                model: App.clipboard.items
                delegate: Rectangle {
                    id: row
                    required property var modelData
                    readonly property int order: page.picked.indexOf(modelData.id)
                    readonly property bool on: page.current === modelData.id && page.picked.length < 2
                    width: items.width; height: 58; radius: 8
                    color: on || order >= 0 ? Theme.accentSoft : hov.hovered ? Theme.fade(Theme.text, 0.045) : "transparent"
                    HoverHandler { id: hov; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: page.look(row.modelData.id); onDoubleTapped: App.clipboard.copy(row.modelData.id) }
                    Rectangle {
                        x: 10; width: 22; height: 22; radius: 6; anchors.verticalCenter: parent.verticalCenter
                        color: row.order >= 0 ? Theme.accent : "#0c0e18"; border.color: row.order >= 0 ? Theme.accentText : "#4b5378"
                        Txt { anchors.centerIn: parent; text: row.order >= 0 ? row.order + 1 : ""; size: 12; bold: true; color: "#ffffff" }
                        MouseArea { anchors.fill: parent; anchors.margins: -7; onClicked: page.mark(row.modelData.id) }
                    }
                    Column {
                        x: 44; width: parent.width - 44 - 104; anchors.verticalCenter: parent.verticalCenter; spacing: 1
                        Txt { text: row.modelData.kind === "secret" ? "•••••••••• " + Theme.t("похоже на ключ") : row.modelData.text.slice(0, 200).replace(/\s+/g, " ").trim(); width: parent.width; elide: Text.ElideRight; mono: row.modelData.kind === "code"; size: row.modelData.kind === "code" ? 13 : 14 }
                        Row {
                            spacing: 7
                            Icon { name: page.icons[row.modelData.kind] || "text-align-left"; size: 13; color: row.modelData.kind === "secret" ? Theme.warn : Theme.muted; anchors.verticalCenter: parent.verticalCenter }
                            Txt { text: App.ago(row.modelData.at) + ", " + Theme.n(row.modelData.text.length, "%1 знак", "%1 знака", "%1 знаков") + (row.modelData.cleaned ? ", " + Theme.t("почищено") : ""); dim: true; size: 12 }
                        }
                    }
                    Row {
                        anchors.right: parent.right; anchors.rightMargin: 6; anchors.verticalCenter: parent.verticalCenter
                        IconBtn { visible: hov.hovered || row.modelData.pinned; size: 30; ico: "push-pin"; on: row.modelData.pinned; hint: row.modelData.pinned ? Theme.t("Открепить") : Theme.t("Закрепить"); onClicked: App.clipboard.pin(row.modelData.id) }
                        IconBtn { visible: hov.hovered; size: 30; ico: "copy"; hint: Theme.t("Скопировать"); onClicked: App.clipboard.copy(row.modelData.id) }
                        IconBtn { visible: hov.hovered; size: 30; ico: "x"; hint: Theme.t("Удалить"); onClicked: App.clipboard.remove(row.modelData.id) }
                    }
                }
            }
            Column {
                anchors.bottom: parent.bottom; width: parent.width; spacing: 9
                Rectangle { width: parent.width; height: 1; color: Theme.line }
                Toggle { width: parent.width; text: Theme.t("Чистить сразу при копировании из PDF и терминала"); checked: App.clipboard.autoClean; onToggled: App.clipboard.autoClean = checked }
                Toggle { width: parent.width; text: Theme.t("Помнить историю после перезапуска (ключи и пароли не сохраняются)"); checked: App.clipboard.keep; onToggled: App.clipboard.keep = checked }
            }
        }
    }

    Panel {
        x: left.width + 16; width: parent.width - x; height: parent.height
        title: page.picked.length > 1 ? Theme.t("Склейка из %1", page.picked.length) : Theme.t("Чистка текста"); ico: page.picked.length > 1 ? "stack-plus" : "broom"
        actions: Btn { small: true; kind: "primary"; ico: "copy"; text: Theme.t("Скопировать"); enabled: page.result !== ""; onClicked: App.clipboard.copyText(page.result) }
        Item {
            anchors.fill: parent
            Column {
                id: tools
                width: parent.width; spacing: 11
                Row {
                    visible: page.picked.length > 1; spacing: 10
                    Txt { text: Theme.t("Между кусками"); dim: true; anchors.verticalCenter: parent.verticalCenter }
                    Seg { small: true; value: page.separator; options: [{ id: "\n", text: Theme.t("новая строка") }, { id: "\n\n", text: Theme.t("пустая строка") }, { id: " ", text: Theme.t("пробел") }, { id: ", ", text: Theme.t("запятая") }]; onPicked: id => page.separator = id }
                }
                Row {
                    visible: page.picked.length < 2; spacing: 10
                    Txt { text: Theme.t("Откуда текст"); dim: true; anchors.verticalCenter: parent.verticalCenter }
                    Seg { id: preset; small: true; options: [{ id: "pdf", text: "PDF", ico: "file-pdf" }, { id: "terminal", text: Theme.t("Терминал"), ico: "terminal" }, { id: "light", text: Theme.t("Обычный"), ico: "text-align-left" }]; onPicked: id => { value = id; page.opts = App.clipboard.presetOptions(id) } }
                }
                Flow {
                    visible: page.picked.length < 2; width: parent.width; spacing: 14
                    Repeater {
                        model: [["joinLines", Theme.t("Склеить строки")], ["spaces", Theme.t("Лишние пробелы")], ["invisible", Theme.t("Невидимые знаки")], ["plainQuotes", Theme.t("Прямые кавычки")], ["dropPrompts", Theme.t("Убрать $ и >>>")], ["oneLine", Theme.t("В одну строку")]]
                        Toggle { required property var modelData; text: modelData[1]; checked: !!page.opts[modelData[0]]; onToggled: { const o = Object.assign({}, page.opts); o[modelData[0]] = checked; page.opts = o } }
                    }
                }
            }
            Column {
                y: tools.height + 14; width: parent.width; spacing: 8
                readonly property int half: (parent.height - y - 60) / 2
                id: panes
                Txt { visible: page.picked.length < 2; text: Theme.t("Было"); dim: true; size: 13 }
                CodeArea { visible: page.picked.length < 2; width: parent.width; height: panes.half; wrap: true; mode: "plain"; text: page.source; onEdited: page.source = text; placeholder: Theme.t("Выберите запись слева или вставьте текст сюда") }
                Txt { text: page.picked.length > 1 ? Theme.t("Получится") : Theme.t("Стало"); dim: true; size: 13 }
                CodeArea { width: parent.width; height: page.picked.length > 1 ? panes.half * 2 + 28 : panes.half; wrap: true; mode: "plain"; readOnly: true; text: page.result }
            }
        }
    }
}
