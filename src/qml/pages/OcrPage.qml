import QtQuick
import QtQuick.Layouts
import Uwm.Core

Sheet {
    id: page
    moduleId: "ocr"
    actions: [
        HotkeyHint { action: "ocr"; anchors.verticalCenter: parent.verticalCenter },
        FolderBtn { folder: false; text: Theme.t("Картинка"); ico: "image"; filters: [Theme.t("Картинки") + " (*.png *.jpg *.jpeg *.webp *.bmp)"]; onChosen: p => App.ocr.openImage(p) },
        Btn { text: Theme.t("Выделить на экране"); ico: "selection"; kind: "primary"; enabled: App.ocr.available; onClicked: App.ocr.trigger() }
    ]
    DropCopy { anchors.fill: parent; onDropped: d => { if (d.hasUrls) App.ocr.openImage(d.urls[0]) } }

    Panel {
        id: left
        width: 390; height: parent.height
        title: Theme.t("Снимок"); ico: "crop"
        Item {
            anchors.fill: parent
            Rectangle {
                id: pic
                width: parent.width; height: 210; radius: 8; color: "#0b0d17"; border.color: Theme.line; clip: true
                Image { anchors.fill: parent; anchors.margins: 6; source: App.ocr.shot; fillMode: Image.PreserveAspectFit; cache: false; smooth: true }
                Column { visible: !App.ocr.shot; anchors.centerIn: parent; spacing: 6
                    Icon { name: "selection"; size: 34; color: Theme.muted; anchors.horizontalCenter: parent.horizontalCenter }
                    Txt { text: Theme.t("Обведите чат игры или лог"); dim: true; size: 13 } }
            }
            CodeArea { id: raw; y: pic.height + 12; width: parent.width; height: parent.height - y - opts.height - 12; wrap: true; mode: "plain"; size: 12; text: App.ocr.text; placeholder: Theme.t("Прочитанный текст. Можно поправить или вставить свой."); onEdited: fix.restart()
                Timer { id: fix; interval: 500; onTriggered: App.ocr.parse(raw.text) } }
            Column {
                id: opts
                anchors.bottom: parent.bottom; width: parent.width; spacing: 10
                Note { visible: !App.ocr.available; width: parent.width; ico: "warning"; tint: Theme.warn; text: Theme.t("Не найден Tesseract. Установите пакеты tesseract и языки к нему.") }
                Row {
                    spacing: 10; visible: App.ocr.available
                    Txt { text: Theme.t("Язык текста"); dim: true; anchors.verticalCenter: parent.verticalCenter }
                    Seg { small: true; value: App.ocr.language; options: App.ocr.languages.filter(l => ["eng", "rus", "ukr"].includes(l)).map(l => ({ id: l, text: l.toUpperCase() })).concat(App.ocr.languages.includes("rus") && App.ocr.languages.includes("eng") ? [{ id: "eng+rus", text: "ENG+RUS" }] : []); onPicked: id => App.ocr.language = id }
                }
                Toggle { width: parent.width; text: Theme.t("Сразу класть результат в блокнот"); checked: App.ocr.toScratch; onToggled: App.ocr.toScratch = checked }
            }
        }
    }
    Panel {
        x: left.width + 16; width: parent.width - x; height: parent.height
        title: App.ocr.kind === "chat" ? Theme.t("Предложения из чата") : App.ocr.kind === "log" ? Theme.t("Лог по строкам") : Theme.t("Результат"); ico: "table"
        actions: [
            Btn { small: true; ico: "note-pencil"; text: Theme.t("В блокнот"); enabled: App.ocr.text !== ""; onClicked: App.ocr.saveToScratch() },
            Btn { small: true; ico: "file-csv"; text: Theme.t("Копировать CSV"); visible: App.ocr.kind === "chat"; onClicked: App.copy(App.ocr.csv()) }
        ]
        Item {
            anchors.fill: parent
            Empty { visible: App.ocr.kind === "text" && !App.ocr.text; ico: App.ocr.busy ? "hourglass-medium" : "table"; title: App.ocr.busy ? Theme.t("Читаю текст") : Theme.t("Таблица появится здесь"); hint: Theme.t("Торговый чат разберётся на ники, предметы и цены, лог разберётся на время, уровень и текст.") }
            CodeArea { visible: App.ocr.kind === "text" && App.ocr.text !== ""; anchors.fill: parent; readOnly: true; wrap: true; mono: false; mode: "plain"; size: 15; text: App.ocr.text }

            // chat: summary per item, then the offers
            Column {
                id: sums
                visible: App.ocr.kind === "chat"
                width: parent.width; spacing: 4
                Row {
                    width: parent.width; height: 24
                    Repeater { model: [[0.40, Theme.t("Предмет")], [0.15, Theme.t("Продают")], [0.15, Theme.t("Покупают")], [0.15, Theme.t("Дешевле всего")], [0.15, Theme.t("Середина")]]; Txt { required property var modelData; required property int index; leftPadding: index ? 0 : 10; width: sums.width * modelData[0]; text: modelData[1]; dim: true; size: 13 } }
                }
                Repeater {
                    model: App.ocr.stats.slice(0, 5)
                    Rectangle {
                        required property var modelData
                        width: sums.width; height: 34; radius: 7; color: Theme.fade(Theme.text, 0.03)
                        Row {
                            anchors.fill: parent
                            Txt { width: sums.width * 0.40; leftPadding: 10; text: modelData.item; bold: true; elide: Text.ElideRight; height: parent.height }
                            Txt { width: sums.width * 0.15; text: modelData.sells; height: parent.height }
                            Txt { width: sums.width * 0.15; text: modelData.buys; height: parent.height }
                            Txt { width: sums.width * 0.15; text: modelData.minSell ? modelData.minSell + " p" : "—"; mono: true; color: Theme.good; height: parent.height }
                            Txt { width: sums.width * 0.15; text: modelData.median ? modelData.median + " p" : "—"; mono: true; height: parent.height }
                        }
                    }
                }
                Item { width: 1; height: 8 }
            }
            Rows {
                id: offers
                visible: App.ocr.kind === "chat"
                y: sums.height; width: parent.width; height: parent.height - y
                model: App.ocr.offers
                delegate: Item {
                    required property var modelData
                    width: offers.width; height: 32
                    Row {
                        anchors.fill: parent; spacing: 10
                        Txt { text: modelData.time; mono: true; size: 13; dim: true; width: 48; height: parent.height }
                        Rectangle { width: 40; height: 21; radius: 5; anchors.verticalCenter: parent.verticalCenter; color: Theme.fade(modelData.action === "WTS" ? Theme.good : modelData.action === "WTB" ? "#5aa9ff" : Theme.warn, 0.18); Txt { anchors.centerIn: parent; text: modelData.action; size: 12; bold: true; color: modelData.action === "WTS" ? Theme.good : modelData.action === "WTB" ? "#7cc7ff" : Theme.warn } }
                        Txt { text: modelData.item + (modelData.note ? " (" + modelData.note + ")" : "") + (modelData.count > 1 ? " ×" + modelData.count : ""); width: offers.width - 48 - 40 - 70 - 150 - 50; elide: Text.ElideRight; height: parent.height }
                        Txt { text: modelData.price ? modelData.price + " p" : "—"; mono: true; width: 70; horizontalAlignment: Text.AlignRight; height: parent.height }
                        Txt { text: modelData.nick; dim: true; size: 13; width: 140; elide: Text.ElideRight; height: parent.height }
                    }
                }
            }
            Rows {
                id: logs
                visible: App.ocr.kind === "log"
                anchors.fill: parent
                model: App.ocr.logLines
                delegate: Row {
                    required property var modelData
                    readonly property color tint: /ERR|FATAL|CRIT/i.test(modelData.level) ? Theme.bad : /WARN/i.test(modelData.level) ? Theme.warn : Theme.muted
                    width: logs.width; height: 28; spacing: 10
                    Txt { text: modelData.time; mono: true; size: 12; dim: true; width: 150; elide: Text.ElideRight; height: parent.height }
                    Txt { text: modelData.level; mono: true; size: 12; bold: true; color: tint; width: 62; height: parent.height }
                    Txt { text: modelData.text; mono: true; size: 13; width: logs.width - 250; elide: Text.ElideRight; height: parent.height }
                }
            }
        }
    }
}
