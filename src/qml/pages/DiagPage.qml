import QtQuick
import QtQuick.Layouts
import Uwm.Core

Sheet {
    id: page
    moduleId: "diag"
    property bool shown: false
    onShownChanged: App.diag.setWatching(shown)
    Component.onCompleted: App.diag.setWatching(shown)
    readonly property var now: App.diag.now
    readonly property var sys: App.diag.system
    actions: Btn { text: Theme.t("Скопировать отчёт"); ico: "copy"; onClicked: App.copy(App.diag.report()) }

    component Gauge: Panel {
        property string value
        property string note
        property alias plot: p
        height: 176
        Item {
            anchors.fill: parent
            PlotView { id: p; y: 34; width: parent.width; height: parent.height - y }
            Txt { text: value; head: true; size: 25; y: -8; color: "#ffffff" }
            Txt { text: note; dim: true; size: 13; anchors.right: parent.right; y: 0 }
        }
    }
    Column {
        id: left
        width: Math.round(parent.width * 0.62); spacing: 14
        height: parent.height
        Row {
            width: parent.width; spacing: 14
            Gauge { width: (parent.width - 14) / 2; title: Theme.t("Процессор"); ico: "cpu"; value: Math.round(page.now.cpu || 0) + "%"; note: page.now.temperature ? Math.round(page.now.temperature) + " °C" : Theme.t("нагрузка %1", page.now.load || ""); plot { values: App.diag.cpu; high: 100; color: Theme.accentText } }
            Gauge { width: (parent.width - 14) / 2; title: Theme.t("Память"); ico: "memory"; value: Math.round(page.now.memory || 0) + "%"; note: page.now.memoryText || ""; plot { values: App.diag.memory; high: 100; color: Theme.accent2 } }
        }
        Row {
            width: parent.width; spacing: 14
            Gauge { width: (parent.width - 14) / 2; title: Theme.t("Сеть"); ico: "wifi-high"; value: page.now.downText || ""; note: Theme.t("отдача %1", page.now.upText || ""); plot { values: App.diag.down; second: App.diag.up; color: Theme.good; secondColor: Theme.warn } }
            Panel {
                width: (parent.width - 14) / 2; height: 176; title: Theme.t("Ядра"); ico: "grid-nine"
                actions: Txt { text: App.diag.cores.length; dim: true; anchors.verticalCenter: parent.verticalCenter }
                Row {
                    id: cores
                    anchors.fill: parent; spacing: 4
                    Repeater {
                        model: App.diag.cores.length
                        Rectangle {
                            required property int index
                            width: Math.max(3, (cores.width - (App.diag.cores.length - 1) * 4) / Math.max(1, App.diag.cores.length)); height: parent.height; radius: 4; color: "#1a1d2e"
                            Rectangle { readonly property real v: App.diag.cores[index] || 0; anchors.bottom: parent.bottom; width: parent.width; height: Math.max(3, parent.height * v / 100); radius: 4; color: v > 85 ? Theme.warn : Theme.accent; Behavior on height { NumberAnimation { duration: Theme.calm } } }
                        }
                    }
                }
            }
        }
        Panel {
            id: diskPanel
            width: parent.width; title: Theme.t("Диски"); ico: "hard-drives"
            Column {
                width: parent.width; spacing: 8
                Repeater {
                    model: App.diag.disks.slice(0, 3)
                    Item {
                        required property var modelData
                        width: parent.width; height: 36
                        Txt { text: modelData.path; bold: true; mono: true; size: 13 }
                        Txt { anchors.right: parent.right; text: Theme.t("свободно %1 из %2", modelData.free, modelData.total) + ", " + modelData.type; dim: true; size: 13 }
                        Rectangle { y: 25; width: parent.width; height: 8; radius: 4; color: "#1a1d2e"; Rectangle { width: Math.max(8, parent.width * modelData.used / 100); height: 8; radius: 4; color: modelData.used > 90 ? Theme.bad : modelData.used > 75 ? Theme.warn : Theme.accent } }
                    }
                }
            }
        }
        Panel {
            width: parent.width; height: left.height - y; title: Theme.t("Журнал"); ico: "scroll"
            actions: Btn { small: true; kind: "ghost"; ico: "broom"; text: Theme.t("Очистить"); enabled: Journal.entries.length > 0; onClicked: Journal.clear() }
            Item {
                anchors.fill: parent
                Txt { visible: !Journal.entries.length; text: Theme.t("Всё, что сделает программа, запишется сюда."); dim: true }
                Rows {
                    id: diary
                    anchors.fill: parent
                    model: Journal.entries
                    delegate: Item {
                        required property var modelData
                        width: diary.width; height: 28
                        Icon { name: (App.modules.find(m => m.id === modelData.module) || { icon: "circuitry" }).icon; size: 16; color: Theme.level(modelData.level); anchors.verticalCenter: parent.verticalCenter }
                        Txt { x: 28; text: modelData.text; size: 13; width: parent.width - 130; elide: Text.ElideRight; height: parent.height }
                        Txt { anchors.right: parent.right; text: App.clock(modelData.at); dim: true; size: 12; height: parent.height }
                    }
                }
            }
        }
    }
    Panel {
        id: about
        x: left.width + 16; width: parent.width - x; height: 236
        title: Theme.t("Компьютер"); ico: "desktop-tower"
        Column {
            width: parent.width; spacing: 6
            Repeater {
                model: [[Theme.t("Система"), page.sys.os], [Theme.t("Ядро"), page.sys.kernel], [Theme.t("Процессор"), page.sys.cpu], [Theme.t("Потоков"), page.sys.threads], [Theme.t("Рабочий стол"), page.sys.desktop], ["Qt", page.sys.qt], [Theme.t("Работает"), page.now.uptime]]
                Row { required property var modelData; width: parent.width; spacing: 10; Txt { text: modelData[0]; dim: true; size: 13; width: 104 } Txt { text: modelData[1] === undefined ? "" : modelData[1]; size: 13; width: parent.width - 114; elide: Text.ElideRight } }
            }
        }
    }
    Panel {
        x: about.x; y: 250; width: about.width; height: parent.height - y
        title: Theme.t("Загруженные библиотеки"); ico: "books"
        actions: Txt { text: App.diag.libraries.length; dim: true; anchors.verticalCenter: parent.verticalCenter }
        Rows {
            id: libs
            anchors.fill: parent
            model: App.diag.libraries
            delegate: Item {
                required property var modelData
                width: libs.width; height: 25
                Txt { text: modelData.name; mono: true; size: 12; width: parent.width - 80; elide: Text.ElideRight; height: parent.height }
                Txt { anchors.right: parent.right; text: modelData.size; dim: true; size: 12; height: parent.height }
            }
        }
    }
}
