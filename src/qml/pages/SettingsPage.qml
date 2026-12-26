import QtQuick
import QtQuick.Layouts
import Uwm.Core

Item {
    id: page
    property string catching: ""

    Txt { x: 26; y: 30; text: Theme.t("Настройки"); head: true; size: 23 }

    Item {
        x: 26; y: 90; width: parent.width - 52; height: parent.height - 112
        Panel {
            id: keysPanel
            width: Math.round(parent.width * 0.56); height: parent.height
            title: Theme.t("Горячие клавиши"); ico: "keyboard"
            actions: Btn { small: true; kind: "ghost"; ico: "arrow-counter-clockwise"; text: Theme.t("Вернуть стандартные"); onClicked: App.resetHotkeys() }
            Item {
                anchors.fill: parent
                Note { id: how; width: parent.width; ico: App.hotkeyBackend === "none" ? "warning" : "check-circle"; tint: App.hotkeyBackend === "none" ? Theme.warn : Theme.good
                    text: App.hotkeyBackend === "kde" ? Theme.t("Работают через KDE, в том числе в Wayland. Их видно и в настройках системы.") : App.hotkeyBackend === "x11" ? Theme.t("Работают через X11.") : App.hotkeyBackend === "windows" ? Theme.t("Работают в любой программе, пока Workspace Manager запущен.") : Theme.t("Система не дала поставить общие клавиши. Назначьте в её настройках команды вида: uwm --scratchpad") }
                Rows {
                    id: keys
                    y: how.height + 12; width: parent.width; height: parent.height - y
                    model: App.hotkeys
                    delegate: Rectangle {
                        id: k
                        required property var modelData
                        readonly property bool wait: page.catching === modelData.id
                        width: keys.width; height: 46; radius: 8
                        color: wait ? Theme.accentSoft : kh.hovered ? Theme.fade(Theme.text, 0.04) : "transparent"
                        HoverHandler { id: kh }
                        Icon { x: 10; name: k.modelData.icon; size: 19; color: Theme.accentText; anchors.verticalCenter: parent.verticalCenter }
                        Txt { x: 42; text: k.modelData.title; width: parent.width - 330; elide: Text.ElideRight; height: parent.height }
                        Row {
                            anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter; spacing: 9
                            Icon { visible: !!k.modelData.error; name: "warning"; size: 18; color: Theme.warn; anchors.verticalCenter: parent.verticalCenter; HoverHandler { id: eh } Tip { shown: eh.hovered; text: k.modelData.error } }
                            Txt { visible: k.wait; text: Theme.t("Нажмите сочетание, Esc отменит"); color: Theme.accentText; size: 13; anchors.verticalCenter: parent.verticalCenter }
                            Keycaps { visible: !k.wait; keys: k.modelData.keys; anchors.verticalCenter: parent.verticalCenter }
                            Txt { visible: !k.wait && !k.modelData.keys; text: Theme.t("не задано"); dim: true; size: 13; anchors.verticalCenter: parent.verticalCenter }
                            IconBtn { size: 30; ico: "pencil-simple"; hint: Theme.t("Изменить"); onClicked: { page.catching = k.modelData.id; trap.forceActiveFocus() } }
                            IconBtn { size: 30; ico: "x"; hint: Theme.t("Отключить"); enabled: !!k.modelData.keys; onClicked: App.setHotkey(k.modelData.id, "") }
                        }
                    }
                }
                Item {
                    id: trap
                    Keys.onPressed: e => {
                        e.accepted = true
                        if (e.key === Qt.Key_Escape) { page.catching = ""; return }
                        const name = App.keyName(e.key, e.modifiers)
                        if (!name || !(e.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier))) return
                        App.setHotkey(page.catching, name)
                        page.catching = ""
                    }
                    onActiveFocusChanged: if (!activeFocus) page.catching = ""
                }
            }
        }
        Column {
            x: keysPanel.width + 16; width: parent.width - x; spacing: 14
            Panel {
                width: parent.width; title: Theme.t("Программа"); ico: "browser"
                Column {
                    width: parent.width; spacing: 13
                    Row { spacing: 12; Txt { text: Theme.t("Язык"); height: 36 } Seg { value: App.lang; options: [{ id: "ru", text: "Русский" }, { id: "uk", text: "Українська" }, { id: "en", text: "English" }]; onPicked: id => App.lang = id } }
                    Toggle { width: parent.width; text: Theme.t("Запускать вместе с компьютером"); hint: Theme.t("Окно не откроется, программа будет ждать в трее"); checked: App.autostart; onToggled: App.autostart = checked }
                    Toggle { width: parent.width; text: Theme.t("При закрытии прятаться в трей"); hint: Theme.t("Иначе горячие клавиши перестанут работать"); checked: App.toTray; onToggled: App.toTray = checked }
                    Toggle { width: parent.width; text: Theme.t("Живые эффекты"); hint: Theme.t("Выключите, если компьютер слабый или работает от батареи"); checked: App.motion; onToggled: App.motion = checked }
                    Btn { ico: "play-circle"; text: Theme.t("Демо-режим"); hint: Theme.t("Программа сама покажет фигуры и эффекты. Данные выдуманные, на компьютере ничего не меняется."); onClicked: page.Window.window.demo = true }
                }
            }
            Panel {
                width: parent.width; title: Theme.t("Команды для терминала и ярлыков"); ico: "terminal"
                Column {
                    width: parent.width; spacing: 2
                    Repeater {
                        model: [["uwm --profile gaming", Theme.t("включить профиль")], ["uwm --scratchpad", Theme.t("блокнот поверх окон")], ["uwm --ocr", Theme.t("прочитать текст с экрана")], ["uwm --page git", Theme.t("открыть нужную страницу")], ["uwm --hidden", Theme.t("запустить в трее")]]
                        Rectangle {
                            required property var modelData
                            width: parent.width; height: 30; radius: 6; color: ch.hovered ? Theme.fade(Theme.text, 0.05) : "transparent"
                            HoverHandler { id: ch; cursorShape: Qt.PointingHandCursor }
                            TapHandler { onTapped: App.copy(modelData[0]) }
                            Txt { x: 8; text: modelData[0]; mono: true; size: 13; height: parent.height }
                            Txt { x: 200; text: modelData[1]; dim: true; size: 13; height: parent.height; width: parent.width - x - 8; elide: Text.ElideRight }
                        }
                    }
                }
            }
            Panel {
                width: parent.width; title: Theme.t("О программе"); ico: "info"
                Column {
                    width: parent.width; spacing: 9
                    Row { spacing: 14; Image { source: "qrc:/images/icon.png"; width: 58; height: 58; mipmap: true } Column { anchors.verticalCenter: parent.verticalCenter; Txt { text: "Ultimate Workspace Manager"; bold: true; size: 16 } Txt { text: Theme.t("Версия %1, автор %2", App.version, App.nick); dim: true; size: 13 } } }
                    Txt { width: parent.width; wrapMode: Text.Wrap; dim: true; size: 13; text: Theme.t("Настройки и данные лежат в %1. Сама программа выходит в интернет только за курсом валют и списком обновлений. Поиск подсказок и статус Discord включаете вы.", App.dataFolder) }
                    Btn { small: true; ico: "folder-open"; text: Theme.t("Открыть папку данных"); onClicked: App.openPath(App.dataFolder) }
                }
            }
        }
    }
}
