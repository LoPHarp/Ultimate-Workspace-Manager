import QtQuick
import QtQuick.Layouts
import Uwm.Core

Sheet {
    id: page
    moduleId: "downloads"
    actions: [
        Toggle { text: Theme.t("Раскладывать само"); checked: App.downloads.automatic; onToggled: App.downloads.automatic = checked; anchors.verticalCenter: parent.verticalCenter },
        Item { width: 8; height: 1 },
        Btn { text: Theme.t("Разложить сейчас"); ico: "magic-wand"; kind: "primary"; enabled: App.downloads.plan.length > 0; onClicked: App.downloads.sortNow() }
    ]
    Component.onCompleted: App.downloads.refresh()

    Panel {
        id: left
        width: Math.round(parent.width * 0.52); height: parent.height
        title: Theme.t("Правила"); ico: "list-checks"
        actions: Btn { small: true; ico: "plus"; text: Theme.t("Правило"); onClicked: App.downloads.addRule() }
        Item {
            anchors.fill: parent
            Column {
                id: where
                width: parent.width; spacing: 8
                RowLayout {
                    width: parent.width
                    Txt { text: Theme.t("Откуда"); dim: true; Layout.preferredWidth: 60 }
                    Txt { text: App.downloads.folder; mono: true; size: 13; Layout.fillWidth: true; elide: Text.ElideMiddle }
                    FolderBtn { small: true; text: Theme.t("Изменить"); current: App.downloads.folder; onChosen: p => App.downloads.folder = p }
                }
                RowLayout {
                    width: parent.width
                    Txt { text: Theme.t("Куда"); dim: true; Layout.preferredWidth: 60 }
                    Txt { text: App.downloads.target; mono: true; size: 13; Layout.fillWidth: true; elide: Text.ElideMiddle }
                    FolderBtn { small: true; text: Theme.t("Изменить"); current: App.downloads.target; onChosen: p => App.downloads.target = p }
                }
                Rectangle { width: parent.width; height: 1; color: Theme.line }
            }
            Rows {
                id: rules
                y: where.height + 10; width: parent.width; height: parent.height - y - tip.height - 10; spacing: 4
                model: App.downloads.rules
                delegate: RowLayout {
                    id: rule
                    required property var modelData
                    required property int index
                    function put(map) { App.downloads.setRule(index, Object.assign({}, modelData, map)) }
                    width: rules.width - 12; height: 44; spacing: 8
                    opacity: modelData.enabled ? 1 : 0.65
                    Toggle { checked: rule.modelData.enabled; onToggled: rule.put({ enabled: checked }) }
                    Icon { name: rule.modelData.icon || "folder"; size: 19; color: Theme.accentText }
                    Field { Layout.preferredWidth: 130; text: Theme.t(rule.modelData.name); onEditingFinished: if (text !== Theme.t(rule.modelData.name)) rule.put({ name: text }) }
                    Field { Layout.fillWidth: true; Layout.minimumWidth: 70; mono: true; font.pixelSize: 13; text: rule.modelData.extText; placeholderText: Theme.t("расширения"); onEditingFinished: if (text !== rule.modelData.extText) rule.put({ extText: text }) }
                    Icon { name: "arrow-right"; size: 14; color: Theme.muted }
                    Field { Layout.preferredWidth: 130; text: rule.modelData.folder; onEditingFinished: if (text !== rule.modelData.folder) rule.put({ folder: text }) }
                    IconBtn { ico: "x"; size: 28; hint: Theme.t("Удалить правило"); onClicked: App.downloads.removeRule(rule.index) }
                }
            }
            Note { id: tip; anchors.bottom: parent.bottom; width: parent.width; ico: "shield-check"; text: Theme.t("Недокачанные файлы (.part, .crdownload) не трогаются. Одинаковые имена получают номер, ничего не перезаписывается.") }
        }
    }
    Panel {
        id: planned
        x: left.width + 16; width: parent.width - x; height: Math.round((parent.height - 16) * 0.58)
        title: App.downloads.plan.length ? Theme.t("Будет разложено: %1", App.downloads.plan.length) : Theme.t("Что лежит в загрузках"); ico: "arrows-split"
        Item {
            anchors.fill: parent
            Empty { visible: !App.downloads.plan.length; ico: "check-circle"; title: Theme.t("Раскладывать нечего"); hint: Theme.t("Новые файлы появятся здесь сразу после скачивания.") }
            Rows {
                id: plan
                anchors.fill: parent
                model: App.downloads.plan
                delegate: Item {
                    required property var modelData
                    width: plan.width; height: 36
                    Row {
                        width: parent.width - 12; height: parent.height; spacing: 9
                        Icon { name: "file"; size: 16; color: Theme.muted; anchors.verticalCenter: parent.verticalCenter }
                        Txt { text: modelData.name; width: parent.width - 25 - to.width - 60; elide: Text.ElideMiddle; height: parent.height }
                        Txt { text: modelData.size; dim: true; size: 12; width: 52; horizontalAlignment: Text.AlignRight; height: parent.height }
                        Rectangle {
                            id: to
                            width: toText.implicitWidth + 20; height: 25; radius: 6; color: Theme.accentSoft; anchors.verticalCenter: parent.verticalCenter
                            Txt { id: toText; anchors.centerIn: parent; text: modelData.duplicate ? Theme.t("%1, уже есть такой", modelData.to) : modelData.to; size: 13; color: modelData.duplicate ? Theme.warn : Theme.accentText }
                        }
                    }
                }
            }
        }
    }
    Panel {
        x: planned.x; y: planned.height + 16; width: planned.width; height: parent.height - y
        title: Theme.t("История"); ico: "clock-counter-clockwise"
        actions: Btn { small: true; ico: "arrow-u-up-left"; text: Theme.t("Отменить последнее"); enabled: App.downloads.history.length > 0; onClicked: App.downloads.undo() }
        Txt { visible: !App.downloads.history.length; text: Theme.t("Здесь появится, что и когда разложено."); dim: true; size: 13 }
        Rows {
            id: hist
            anchors.fill: parent
            model: App.downloads.history
            delegate: Row {
                required property var modelData
                width: hist.width; height: 30; spacing: 10
                Txt { text: App.clock(modelData.at); dim: true; size: 13; width: 84; height: parent.height }
                Txt { text: modelData.count; bold: true; width: 26; height: parent.height }
                Txt { text: modelData.names; size: 13; width: parent.width - 140; elide: Text.ElideRight; height: parent.height }
            }
        }
    }
}
