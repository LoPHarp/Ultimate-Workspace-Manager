import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Uwm.Core

Sheet {
    id: page
    moduleId: "profiles"
    property string editing: App.profiles.current
    property var draft: App.profiles.get(editing)
    property var plan: ({ close: [], keep: [], launch: [] })
    readonly property color tint: draft.color || Theme.accent

    function reload() { draft = App.profiles.get(editing); plan = App.profiles.plan(editing) }
    function change(key, value) { const d = Object.assign({}, draft); d[key] = value; draft = d; App.profiles.save(d); plan = App.profiles.plan(editing) }
    function changeIn(group, key, value) { const g = Object.assign({}, draft[group]); g[key] = value; change(group, g) }
    function changeItem(row, map) { const l = draft.launch.slice(); if (map) l[row] = Object.assign({}, l[row], map); else l.splice(row, 1); change("launch", l) }
    onEditingChanged: reload()
    Component.onCompleted: reload()
    Connections { target: App.profiles; function onCurrentChanged() { page.editing = App.profiles.current; page.reload() } }

    readonly property var kinds: [
        { id: "app", text: Theme.t("Программа"), ico: "app-window", hint: Theme.t("Команда, например code или steam") },
        { id: "server", text: Theme.t("Сервер"), ico: "plugs-connected", hint: Theme.t("Работает внутри, вывод виден, гаснет вместе с профилем") },
        { id: "script", text: Theme.t("Скрипт"), ico: "terminal", hint: Theme.t("Выполнить один раз") },
        { id: "folder", text: Theme.t("Папка"), ico: "folder", hint: Theme.t("Открыть в проводнике") },
        { id: "url", text: Theme.t("Сайт"), ico: "link", hint: Theme.t("Адрес страницы") },
        { id: "mount", text: Theme.t("Диск"), ico: "hard-drives", hint: Theme.t("Подключить раздел или сетевую папку") }]

    actions: [
        Btn { text: Theme.t("Папка с файлами JSON"); ico: "file-code"; kind: "ghost"; onClicked: App.openPath(App.profiles.folder) },
        Btn { text: page.editing === App.profiles.current ? Theme.t("Включить заново") : Theme.t("Включить профиль"); ico: "power"; kind: "primary"; enabled: !App.profiles.switching; onClicked: App.profiles.switchTo(page.editing) }
    ]

    Column {
        id: list
        width: 208
        spacing: 6
        Repeater {
            model: App.profiles.profiles
            Rectangle {
                id: item
                required property var modelData
                readonly property bool on: page.editing === modelData.id
                width: list.width; height: 56; radius: 10
                color: on ? Theme.fade(modelData.color, 0.18) : area.containsMouse ? Theme.panelAlt : Qt.rgba(0.067, 0.075, 0.122, 0.8)
                border.color: on ? modelData.color : Theme.line
                Rectangle { x: 11; width: 34; height: 34; radius: 17; anchors.verticalCenter: parent.verticalCenter; color: Theme.fade(item.modelData.color, 0.2); Icon { anchors.centerIn: parent; name: item.modelData.icon; size: 19; color: Qt.lighter(item.modelData.color, 1.25) } }
                Column {
                    x: 55; anchors.verticalCenter: parent.verticalCenter
                    Txt { text: Theme.t(item.modelData.name); bold: true; width: list.width - 66; elide: Text.ElideRight }
                    Txt { text: item.modelData.id === App.profiles.current ? Theme.t("Включён") : Theme.t("Запустит: %1", item.modelData.launch.filter(l => l.enabled).length); size: 12; color: item.modelData.id === App.profiles.current ? Theme.good : Theme.muted }
                }
                MouseArea { id: area; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: page.editing = item.modelData.id }
            }
        }
        Btn { width: parent.width; text: Theme.t("Новый профиль"); ico: "plus"; onClicked: page.editing = App.profiles.create(Theme.t("Новый профиль")) }
    }

    Scroller {
        id: middle
        x: list.width + 16
        width: parent.width - x - right.width - 16
        height: parent.height

        Panel {
            width: parent.width; title: Theme.t("Облик"); ico: "palette"
            Column {
                width: parent.width; spacing: 12
                RowLayout {
                    width: parent.width; spacing: 8
                    Field { Layout.fillWidth: true; text: Theme.t(page.draft.name || ""); onEditingFinished: if (text !== Theme.t(page.draft.name)) page.change("name", text) }
                    IconBtn { ico: "trash"; hint: Theme.t("Удалить профиль"); size: 36; onClicked: { App.profiles.remove(page.editing); page.editing = App.profiles.current } }
                }
                Row {
                    spacing: 9
                    Repeater {
                        model: ["#7d7bff", "#5aa9ff", "#35d6c0", "#6fe07a", "#ffb84a", "#ff7a45", "#ff4d8f", "#c06bff"]
                        Rectangle {
                            required property string modelData
                            required property int index
                            width: 28; height: 28; radius: 14
                            color: modelData
                            border.width: page.draft.color === modelData ? 3 : 0
                            border.color: "#ffffff"
                            HoverHandler { cursorShape: Qt.PointingHandCursor }
                            // every colour has its own figure, the row below can still change it
                            TapHandler { onTapped: { page.change("shape", [0, 3, 4, 5, 1, 6, 2, 7][index]); page.change("color", modelData) } }
                        }
                    }
                }
                Flow {
                    width: parent.width; spacing: 12
                    Seg {
                        small: true
                        options: [{ id: 0, ico: "cube", text: Theme.t("Кристалл") }, { id: 1, ico: "globe-hemisphere-west", text: Theme.t("Сфера") }, { id: 2, ico: "star-four", text: Theme.t("Звезда") },
                            { id: 3, ico: "infinity", text: Theme.t("Узел") }, { id: 4, ico: "cube-focus", text: Theme.t("Тессеракт") }, { id: 5, ico: "dna", text: Theme.t("Спираль") },
                            { id: 6, ico: "sun", text: Theme.t("Солнце") }, { id: 7, ico: "diamonds-four", text: Theme.t("Октаэдры") }]
                        value: page.draft.shape
                        onPicked: id => page.change("shape", id)
                    }
                    Flow {
                    width: Math.min(parent.width, 12 * 35); spacing: 1
                    Repeater {
                        model: ["code", "graduation-cap", "game-controller", "briefcase", "film-strip", "music-notes", "paint-brush", "chart-line-up", "moon", "coffee", "rocket-launch", "headset"]
                        IconBtn { required property string modelData; ico: modelData; on: page.draft.icon === modelData; size: 34; onClicked: page.change("icon", modelData) }
                    }
                    }
                }
            }
        }

        Panel {
            width: parent.width; title: Theme.t("Запустить"); ico: "rocket-launch"
            actions: Btn { small: true; text: Theme.t("Добавить"); ico: "plus"; onClicked: page.change("launch", page.draft.launch.concat([{ type: "app", title: "", target: "", cwd: "", delay: 0, enabled: true }])) }
            Column {
                width: parent.width; spacing: 8
                Txt { visible: !(page.draft.launch || []).length; text: Theme.t("Список пуст: профиль только закроет лишнее и настроит звук."); dim: true; width: parent.width; wrapMode: Text.Wrap }
                Repeater {
                    model: page.draft.launch
                    RowLayout {
                        id: rowItem
                        required property var modelData
                        required property int index
                        width: parent.width; spacing: 7
                        Toggle { checked: rowItem.modelData.enabled; onToggled: page.changeItem(rowItem.index, { enabled: checked }) }
                        Pick {
                            Layout.preferredWidth: rowItem.width < 480 ? 136 : 150
                            model: page.kinds; textRole: "text"
                            currentIndex: page.kinds.findIndex(k => k.id === rowItem.modelData.type)
                            onActivated: i => page.changeItem(rowItem.index, { type: page.kinds[i].id })
                        }
                        Field { Layout.fillWidth: true; Layout.minimumWidth: 90; mono: true; text: rowItem.modelData.target; placeholderText: (page.kinds.find(k => k.id === rowItem.modelData.type) || {}).hint || ""; onEditingFinished: if (text !== rowItem.modelData.target) page.changeItem(rowItem.index, { target: text }) }
                        IconBtn { ico: "play"; hint: Theme.t("Запустить сейчас"); onClicked: App.profiles.runItem(rowItem.modelData) }
                        IconBtn { ico: "x"; hint: Theme.t("Убрать"); onClicked: page.changeItem(rowItem.index, null) }
                    }
                }
            }
        }

        Panel {
            width: parent.width; title: Theme.t("Звук и статус"); ico: "headphones"
            GridLayout {
                width: parent.width; columns: 2; columnSpacing: 14; rowSpacing: 10
                Txt { text: Theme.t("Выход звука"); dim: true }
                Pick {
                    Layout.fillWidth: true
                    readonly property var choices: [{ name: Theme.t("Не менять"), v: "" }].concat(App.audio.outputs.map(o => ({ name: o.name, v: o.name })))
                    model: choices; textRole: "name"
                    currentIndex: Math.max(0, choices.findIndex(o => o.v === (page.draft.audio || {}).output))
                    onActivated: i => page.changeIn("audio", "output", choices[i].v)
                }
                Txt { text: Theme.t("Пресет микрофона"); dim: true }
                Pick {
                    Layout.fillWidth: true
                    readonly property var choices: [{ name: Theme.t("Не менять"), id: "" }].concat(App.audio.presets.map(p => ({ name: Theme.t(p.name), id: p.id })))
                    model: choices; textRole: "name"
                    currentIndex: Math.max(0, choices.findIndex(o => o.id === (page.draft.audio || {}).micPreset))
                    onActivated: i => page.changeIn("audio", "micPreset", choices[i].id)
                }
                Txt { text: Theme.t("Подпись в Discord"); dim: true }
                RowLayout {
                    Layout.fillWidth: true
                    Field { Layout.fillWidth: true; Layout.minimumWidth: 60; text: Theme.t((page.draft.discord || {}).details || ""); placeholderText: Theme.t("Первая строка"); onEditingFinished: page.changeIn("discord", "details", text) }
                    Field { Layout.fillWidth: true; Layout.minimumWidth: 60; text: (page.draft.discord || {}).state || ""; placeholderText: Theme.t("Вторая строка"); onEditingFinished: page.changeIn("discord", "state", text) }
                }
            }
        }

        Panel {
            visible: App.profiles.servers.length > 0
            width: parent.width; title: Theme.t("Работают серверы"); ico: "plugs-connected"
            Column {
                width: parent.width; spacing: 10
                Repeater {
                    model: App.profiles.servers
                    Column {
                        required property var modelData
                        width: parent.width; spacing: 5
                        RowLayout {
                            width: parent.width
                            Lamp { state_: "on" }
                            Txt { text: modelData.title || modelData.command; bold: true; Layout.fillWidth: true; elide: Text.ElideRight }
                            Btn { small: true; text: Theme.t("Остановить"); ico: "stop"; onClicked: App.profiles.stopServer(modelData.pid) }
                        }
                        CodeArea { width: parent.width; height: 84; readOnly: true; mode: "log"; size: 12; text: modelData.log; stickToEnd: true }
                    }
                }
            }
        }
    }

    Panel {
        id: right
        width: 330; height: parent.height
        anchors.right: parent.right
        title: "Smart Kill"; ico: "skull"
        actions: Toggle { checked: !!page.draft.smartKill; onToggled: page.change("smartKill", checked) }
        Item {
            anchors.fill: parent
            Txt {
                id: sum
                width: parent.width; wrapMode: Text.Wrap; dim: !page.draft.smartKill || page.plan.close.length === 0
                text: !page.draft.smartKill ? Theme.t("Выключен, программы не закрываются. Отметьте, что должно остаться, и включите.")
                    : page.plan.close.length ? Theme.t("Закроет программ: %1, освободит около %2", page.plan.close.length, page.plan.freed) : Theme.t("Закрывать нечего: всё, что запущено, в белом списке.")
            }
            Rows {
                id: apps
                y: sum.height + 12; width: parent.width; height: parent.height - y - foot.height - 10
                spacing: 2
                model: App.profiles.running
                section.property: "modelData.protected"
                delegate: Rectangle {
                    id: appRow
                    required property var modelData
                    readonly property bool dies: page.plan.close.some(c => c.id === modelData.id)
                    width: apps.width; height: modelData.protected ? 36 : 44; radius: 8
                    color: dies && page.draft.smartKill ? Theme.fade(Theme.bad, 0.08) : hov.hovered ? Theme.fade(Theme.text, 0.04) : "transparent"
                    HoverHandler { id: hov }
                    Image { x: 8; source: "image://app/" + encodeURIComponent((appRow.modelData.icon || "") + "|application-x-executable"); sourceSize: Qt.size(26, 26); width: 26; height: 26; anchors.verticalCenter: parent.verticalCenter }
                    Column {
                        x: 44; anchors.verticalCenter: parent.verticalCenter
                        Txt { text: appRow.modelData.name; width: apps.width - 170; elide: Text.ElideRight; size: 14 }
                        Txt { visible: !appRow.modelData.protected; text: appRow.modelData.memory; dim: true; size: 12 }
                    }
                    Row {
                        anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter; spacing: 4
                        Txt { visible: appRow.modelData.protected; text: Theme.t("система"); dim: true; size: 12; anchors.verticalCenter: parent.verticalCenter }
                        Btn {
                            visible: !appRow.modelData.protected
                            small: true
                            kind: appRow.dies ? page.draft.smartKill ? "danger" : "ghost" : "normal"
                            text: appRow.dies ? Theme.t("Закроется") : Theme.t("Остаётся")
                            hint: appRow.dies ? Theme.t("Нажмите, чтобы добавить в белый список") : Theme.t("Нажмите, чтобы убрать из белого списка")
                            onClicked: {
                                const keep = (page.draft.keep || []).filter(k => k.toLowerCase() !== appRow.modelData.exec.toLowerCase() && k.toLowerCase() !== appRow.modelData.name.toLowerCase() && k.toLowerCase() !== appRow.modelData.id.toLowerCase())
                                page.change("keep", appRow.dies ? keep.concat([appRow.modelData.exec || appRow.modelData.name]) : keep)
                            }
                        }
                    }
                }
            }
            Column {
                id: foot
                anchors.bottom: parent.bottom
                width: parent.width; spacing: 8
                Note { width: parent.width; ico: "shield-check"; text: Theme.t("Сначала программу просят закрыться по-хорошему, чтобы она успела сохраниться. Системные процессы не трогаются никогда.") }
                Btn { width: parent.width; small: true; text: Theme.t("Обновить список"); ico: "arrows-clockwise"; onClicked: page.plan = App.profiles.plan(page.editing) }
            }
        }
    }
}
