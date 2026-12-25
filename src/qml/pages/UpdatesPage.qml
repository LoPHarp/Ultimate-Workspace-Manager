import QtQuick
import QtQuick.Layouts
import Uwm.Core

Sheet {
    id: page
    moduleId: "updates"
    actions: [
        Btn { text: Theme.t("Проверить"); ico: "arrows-clockwise"; enabled: !App.updates.busy; onClicked: App.updates.check() },
        Btn { text: App.updates.busy && App.updates.log ? Theme.t("Остановить") : Theme.t("Обновить всё"); ico: App.updates.busy && App.updates.log ? "stop" : "download-simple"; kind: "primary"; enabled: App.updates.busy ? App.updates.log !== "" : App.updates.packages.length > 0; onClicked: App.updates.busy ? App.updates.cancel() : App.updates.upgrade("") }
    ]
    Empty { visible: !App.updates.managers.length; ico: "package"; title: Theme.t("Менеджеры пакетов не найдены"); hint: Theme.t("Понимаю apt, dnf, pacman, zypper, flatpak, snap, npm, pipx и winget.") }
    Column {
        id: left
        visible: App.updates.managers.length > 0
        width: 300; spacing: 10
        Repeater {
            model: App.updates.managers
            Rectangle {
                id: m
                required property var modelData
                width: parent.width; height: err.visible ? 104 : 84; radius: 11
                color: Qt.rgba(0.067, 0.075, 0.122, 0.9); border.color: modelData.running ? Theme.accent : Theme.line
                Txt { x: 15; y: 10; text: m.modelData.title; bold: true; size: 16 }
                Txt { anchors.right: parent.right; anchors.rightMargin: 15; y: 8; text: m.modelData.checked ? m.modelData.count : "?"; head: true; size: 24; color: m.modelData.count ? Theme.warn : m.modelData.checked ? Theme.good : Theme.muted }
                Row {
                    x: 9; y: 44; spacing: 6
                    Btn { small: true; text: m.modelData.running ? Theme.t("Работает…") : Theme.t("Обновить"); ico: m.modelData.root ? "shield" : "download-simple"; enabled: !App.updates.busy && m.modelData.count > 0; hint: m.modelData.root ? Theme.t("Система спросит пароль") : ""; onClicked: App.updates.upgrade(m.modelData.id) }
                    IconBtn { size: 30; ico: "terminal"; hint: m.modelData.command; onClicked: App.copy(m.modelData.command) }
                }
                Txt { id: err; visible: !!m.modelData.error; x: 15; y: 78; width: parent.width - 30; text: m.modelData.error; size: 12; color: Theme.warn; elide: Text.ElideRight }
            }
        }
        Toggle { width: parent.width; topPadding: 6; text: Theme.t("Проверять раз в день"); hint: App.updates.checkedAt ? Theme.t("Последний раз %1", App.ago(App.updates.checkedAt)) : ""; checked: App.updates.daily; onToggled: App.updates.daily = checked }
    }
    Panel {
        id: list
        visible: App.updates.managers.length > 0
        x: left.width + 16; width: parent.width - x; height: App.updates.log ? Math.round((parent.height - 16) * 0.5) : parent.height
        title: App.updates.packages.length ? Theme.t("Ждут обновления: %1", App.updates.packages.length) : Theme.t("Пакеты"); ico: "package"
        Item {
            anchors.fill: parent
            Empty { visible: !App.updates.packages.length; ico: App.updates.checkedAt ? "check-circle" : "magnifying-glass"; title: App.updates.checkedAt ? Theme.t("Всё свежее") : Theme.t("Ещё не проверял"); hint: App.updates.checkedAt ? "" : Theme.t("Нажмите «Проверить»: посмотрю все менеджеры пакетов по очереди.") }
            Rows {
                id: packs
                anchors.fill: parent
                model: App.updates.packages
                delegate: Item {
                    required property var modelData
                    width: packs.width; height: 33
                    Row {
                        anchors.fill: parent; spacing: 10
                        Txt { text: modelData.name; bold: true; width: packs.width * 0.40; elide: Text.ElideRight; height: parent.height }
                        Txt { text: modelData.from; mono: true; size: 13; dim: true; width: packs.width * 0.20; elide: Text.ElideRight; height: parent.height }
                        Icon { name: "arrow-right"; size: 13; opacity: modelData.from ? 1 : 0; color: Theme.muted; anchors.verticalCenter: parent.verticalCenter }
                        Txt { text: modelData.to; mono: true; size: 13; color: Theme.good; width: packs.width * 0.20; elide: Text.ElideRight; height: parent.height }
                        Txt { text: modelData.manager; dim: true; size: 13; height: parent.height }
                    }
                }
            }
        }
    }
    CodeArea {
        visible: App.updates.log !== ""
        x: list.x; y: list.height + 16; width: list.width; height: parent.height - y
        readOnly: true; mode: "log"; size: 12; text: App.updates.log; stickToEnd: true
    }
}
