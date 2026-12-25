import QtQuick
import QtQuick.Layouts
import Uwm.Core

Sheet {
    id: page
    moduleId: "pocket"
    actions: [
        HotkeyHint { action: "pocket"; anchors.verticalCenter: parent.verticalCenter },
        Btn { text: Theme.t("Открыть папку кармана"); ico: "folder-open"; kind: "ghost"; onClicked: App.openPath(App.pocket.folder) }
    ]
    Panel {
        id: left
        width: 350; height: parent.height
        title: Theme.t("Как работает"); ico: "tray-arrow-down"
        Item {
            anchors.fill: parent
            // a small picture of the screen
            Rectangle {
                id: demo
                width: parent.width; height: 178; radius: 10; color: "#0b0d17"; border.color: Theme.line; clip: true
                readonly property bool toLeft: App.pocket.side === "left"
                Rectangle { x: 26; y: 24; width: parent.width - 100; height: 104; radius: 7; color: "#141726"; border.color: Theme.line
                    Repeater { model: 3; Rectangle { required property int index; x: 12; y: 16 + index * 20; width: 110 - index * 22; height: 7; radius: 3.5; color: "#2a2f47" } } }
                Rectangle { id: strip; x: demo.toLeft ? 0 : parent.width - width; y: 42; width: 30; height: 92; radius: 9; color: Theme.accentSoft; border.color: Theme.accent; Icon { anchors.centerIn: parent; name: "tray-arrow-down"; size: 18; color: Theme.accentText } }
                Rectangle {
                    id: doc
                    width: 32; height: 38; radius: 5; color: Theme.text
                    Icon { anchors.centerIn: parent; name: "file-text"; size: 20; color: Theme.bg }
                    SequentialAnimation {
                        running: page.visible && Theme.motion; loops: Animation.Infinite
                        PropertyAction { target: doc; property: "opacity"; value: 1 }
                        PropertyAction { target: doc; property: "y"; value: 74 }
                        NumberAnimation { target: doc; property: "x"; from: 110; to: demo.toLeft ? 2 : demo.width - 34; duration: 1500; easing.type: Easing.InOutCubic }
                        NumberAnimation { target: doc; property: "opacity"; to: 0; duration: 260 }
                        PauseAnimation { duration: 900 }
                    }
                }
            }
            Column {
                y: demo.height + 16; width: parent.width; spacing: 14
                Txt { width: parent.width; wrapMode: Text.Wrap; lineHeight: 1.18; text: Theme.t("Потяните файл или выделенный текст к краю экрана: выедет полка, бросьте его туда. Потом откройте любую программу и вытащите обратно.") }
                Toggle { width: parent.width; text: Theme.t("Полка у края экрана"); checked: App.pocket.edge; onToggled: App.pocket.edge = checked }
                Seg { options: [{ id: "left", text: Theme.t("Слева"), ico: "align-left" }, { id: "right", text: Theme.t("Справа"), ico: "align-right" }]; value: App.pocket.side; onPicked: id => App.pocket.side = id }
                Column {
                    width: parent.width; spacing: 5
                    Txt { text: App.pocket.hours ? Theme.t("Убирать то, что лежит дольше %1", App.left(App.pocket.hours * 3600)) : Theme.t("Хранить, пока не уберу сам"); width: parent.width; wrapMode: Text.Wrap }
                    Slide { width: parent.width; from: 0; to: 168; stepSize: 6; value: App.pocket.hours; onMoved: App.pocket.hours = value }
                }
            }
            Note { anchors.bottom: parent.bottom; width: parent.width; ico: "shield-check"; text: Theme.t("В карман ложится копия, исходный файл остаётся на месте.") }
        }
    }
    Panel {
        id: shelf
        x: left.width + 16; width: parent.width - x; height: parent.height
        title: Theme.t("Сейчас в кармане"); ico: "files"
        border.color: drop.containsDrag ? Theme.accent : Theme.line
        actions: [
            FolderBtn { small: true; text: Theme.t("Сохранить всё"); enabled: App.pocket.items.length > 0; onChosen: p => App.pocket.saveAll(p) },
            Btn { small: true; ico: "trash"; text: Theme.t("Опустошить"); enabled: App.pocket.items.length > 0; onClicked: App.pocket.clear() }
        ]
        DropCopy { id: drop; anchors.fill: parent; onDropped: d => { if (d.hasUrls) App.pocket.add(d.urls); else if (d.hasText) App.pocket.addText(d.text) } }
        Item {
            anchors.fill: parent
            Empty { visible: !App.pocket.items.length; ico: "tray-arrow-down"; title: Theme.t("Карман пуст"); hint: Theme.t("Бросьте файлы прямо сюда или к краю экрана.") }
            GridView {
                id: grid
                anchors.fill: parent; clip: true
                cellWidth: Math.floor(width / Math.max(1, Math.floor(width / 158))); cellHeight: 158
                model: App.pocket.items
                delegate: PocketItem { width: grid.cellWidth - 10; height: grid.cellHeight - 10 }
            }
        }
    }
}
