import QtQuick
import QtQuick.Layouts
import Uwm.Core

Sheet {
    id: page
    moduleId: "git"
    property string confirm: ""
    actions: [
        Toggle { text: Theme.t("Следить"); checked: App.git.enabled; onToggled: App.git.enabled = checked; anchors.verticalCenter: parent.verticalCenter },
        Item { width: 8; height: 1 },
        FolderBtn { text: Theme.t("Добавить проект"); onChosen: p => App.git.addProject(p) }
    ]
    DropCopy { anchors.fill: parent; onDropped: d => { if (d.hasUrls) d.urls.forEach(u => App.git.addProject(u)) } }

    Item {
        id: left
        width: 400; height: parent.height
        Rows {
            id: list
            width: parent.width; height: parent.height - rule.height - 14
            spacing: 10
            model: App.git.projects
            delegate: Rectangle {
                id: card
                required property var modelData
                readonly property bool on: App.git.selected === modelData.path
                width: list.width; height: 142; radius: 11
                color: on ? Qt.rgba(0.10, 0.115, 0.185, 0.95) : Qt.rgba(0.067, 0.075, 0.122, 0.88)
                border.color: on ? Theme.accentLine : Theme.line
                HoverHandler { id: hov; cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: App.git.selected = card.modelData.path }
                Txt { x: 15; y: 11; text: card.modelData.name; bold: true; size: 16; width: parent.width - 130; elide: Text.ElideRight }
                Row { x: 15; y: 35; spacing: 5; Icon { name: "git-branch"; size: 14; color: Theme.accentText; anchors.verticalCenter: parent.verticalCenter } Txt { text: card.modelData.branch || "—"; mono: true; size: 13; dim: true } }
                Row {
                    anchors.right: parent.right; anchors.rightMargin: 8; y: 8
                    IconBtn { visible: hov.hovered; ico: "x"; hint: Theme.t("Больше не следить"); onClicked: App.git.removeProject(card.modelData.path) }
                    Btn { small: true; height: 32; ico: "camera"; text: Theme.t("Копия"); hint: Theme.t("Сделать страховочную копию сейчас"); enabled: !card.modelData.working; onClicked: App.git.snapshotNow(card.modelData.path) }
                }
                // activity of the day: 24 bars
                Row {
                    x: 15; y: 62; spacing: 3; height: 26
                    Repeater {
                        model: card.modelData.edits
                        Rectangle { required property var modelData; required property int index; width: (list.width - 30 - 23 * 3) / 24; height: 3 + Math.min(23, modelData * 2.2); y: 26 - height; radius: 1.5; color: modelData > 0 ? Theme.accent : index === new Date().getHours() ? "#4b5378" : "#262b42" }
                    }
                }
                Txt {
                    x: 15; y: 95; width: parent.width - 30; elide: Text.ElideRight; size: 13
                    color: card.modelData.changed ? Theme.warn : Theme.good
                    text: card.modelData.changed ? Theme.n(card.modelData.changed, "Не закоммичен %1 файл", "Не закоммичены %1 файла", "Не закоммичено %1 файлов") + (card.modelData.left >= 0 ? ", " + Theme.t("копия через %1", App.left(card.modelData.left)) : "") : Theme.t("Всё закоммичено")
                }
                Txt { x: 15; y: 115; width: parent.width - 30; elide: Text.ElideRight; size: 13; dim: true; text: Theme.t("Коммит %1", App.ago(card.modelData.commitAt)) + (card.modelData.message ? ": " + card.modelData.message : "") }
            }
        }
        Empty { visible: !App.git.projects.length; ico: "git-branch"; title: Theme.t("Пока ни одного проекта"); hint: Theme.t("Добавьте папку с git. Если вы забудете сделать коммит, программа сама отложит копию.") }
        Panel {
            id: rule
            anchors.bottom: parent.bottom; width: parent.width
            Column {
                width: parent.width; spacing: 9
                Txt { text: Theme.t("Копия, если нет коммита дольше %1", App.left(App.git.minutes * 60)); width: parent.width; wrapMode: Text.Wrap }
                Slide { width: parent.width; from: 15; to: 720; stepSize: 15; value: App.git.minutes; onMoved: App.git.minutes = value }
                Note { width: parent.width; ico: "shield-check"; text: Theme.t("Копии лежат в скрытой ветке. История, индекс и файлы проекта не меняются, на GitHub они не уходят.") }
            }
        }
    }

    Panel {
        x: left.width + 16; width: parent.width - x; height: parent.height
        title: Theme.t("Страховочные копии"); ico: "clock-counter-clockwise"
        Item {
            anchors.fill: parent
            Empty { visible: !App.git.snapshots.length; ico: "shield-check"; title: Theme.t("Копий ещё нет"); hint: Theme.t("Первая появится по таймеру или по кнопке «Копия».") }
            Rows {
                id: snaps
                visible: App.git.snapshots.length > 0
                width: parent.width; height: Math.min(contentHeight, 178); spacing: 2
                model: App.git.snapshots
                delegate: Rectangle {
                    required property var modelData
                    readonly property bool on: App.git.diffOf === modelData.hash
                    width: snaps.width; height: 42; radius: 8
                    color: on ? Theme.accentSoft : sh.hovered ? Theme.fade(Theme.text, 0.05) : "transparent"
                    HoverHandler { id: sh; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: App.git.showDiff(modelData.hash) }
                    Row {
                        x: 11; spacing: 13; height: parent.height
                        Icon { name: "git-commit"; size: 18; color: on ? Theme.accentText : Theme.muted; anchors.verticalCenter: parent.verticalCenter }
                        Txt { text: App.clock(modelData.at); bold: true; height: parent.height; width: 92 }
                        Txt { text: modelData.hash.slice(0, 7); mono: true; dim: true; size: 13; height: parent.height }
                        Txt { text: Theme.n(modelData.files, "%1 файл", "%1 файла", "%1 файлов"); height: parent.height }
                        Txt { text: "+" + modelData.plus; mono: true; size: 13; color: Theme.good; height: parent.height }
                        Txt { text: "−" + modelData.minus; mono: true; size: 13; color: "#ff7f8f"; height: parent.height }
                    }
                    Btn { visible: on || sh.hovered; anchors.right: parent.right; anchors.rightMargin: 7; anchors.verticalCenter: parent.verticalCenter; small: true; ico: "arrow-u-up-left"; text: Theme.t("Достать в ветку"); hint: Theme.t("Создаст обычную ветку с этой копией. Текущие файлы не тронет."); onClicked: App.git.restore(modelData.hash) }
                }
            }
            CodeArea { visible: App.git.snapshots.length > 0; y: snaps.height + 12; width: parent.width; height: parent.height - y; readOnly: true; mode: "diff"; text: App.git.diff }
        }
    }
}
