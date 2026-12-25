import QtQuick
import QtQuick.Layouts
import Uwm.Core

Sheet {
    id: page
    moduleId: "calc"
    readonly property var answer: App.calc.evaluate(input.text)
    actions: HotkeyHint { action: "calc"; text: Theme.t("Выделите пример в любом тексте и нажмите"); anchors.verticalCenter: parent.verticalCenter }

    Panel {
        id: main
        width: Math.round(parent.width * 0.60); height: 262
        Item {
            anchors.fill: parent
            Field {
                id: input
                width: parent.width; height: 58; mono: true; font.pixelSize: 22; leftPadding: 18
                text: "150 usd in uah"
                placeholderText: "150 usd in uah"
                onAccepted: if (page.answer.ok) { App.calc.put(text, page.answer.text); App.copy(page.answer.text) }
            }
            Txt { x: 4; y: 78; text: page.answer.ok ? page.answer.text : input.text ? page.answer.error : ""; head: page.answer.ok; size: page.answer.ok ? 50 : 16; width: parent.width - 10; elide: Text.ElideRight; color: page.answer.ok ? "#ffffff" : Theme.warn; wrapMode: page.answer.ok ? Text.NoWrap : Text.Wrap }
            Txt { x: 4; y: 146; text: page.answer.detail || ""; dim: true; width: parent.width - 10; elide: Text.ElideRight }
            Row {
                anchors.bottom: parent.bottom; spacing: 8
                Btn { text: Theme.t("Скопировать ответ"); ico: "copy"; kind: "primary"; enabled: page.answer.ok; onClicked: { App.calc.put(input.text, page.answer.text); App.copy(page.answer.text) } }
                Btn { text: Theme.t("Очистить"); kind: "ghost"; onClicked: { input.text = ""; input.forceActiveFocus() } }
            }
        }
    }
    Panel {
        x: main.width + 16; width: parent.width - x; height: 262
        title: Theme.t("Курс НБУ"); ico: "currency-circle-dollar"
        actions: Btn { small: true; ico: "arrows-clockwise"; text: Theme.t("Обновить"); onClicked: App.calc.updateRates() }
        Column {
            width: parent.width; spacing: 0
            Repeater {
                model: ["USD", "EUR", "PLN", "GBP"]
                Item {
                    required property string modelData
                    width: parent.width; height: 38
                    Txt { text: "1 " + modelData; dim: true; anchors.verticalCenter: parent.verticalCenter }
                    Txt { anchors.right: parent.right; text: App.calc.rates[modelData] ? Number(App.calc.rates[modelData]).toFixed(2) + " UAH" : "—"; mono: true; size: 16; anchors.verticalCenter: parent.verticalCenter }
                    Rectangle { y: 37; width: parent.width; height: 1; color: Theme.line }
                }
            }
            Txt { topPadding: 8; text: App.calc.rates.date ? Theme.t("На %1, всего валют: %2", App.calc.rates.date, App.calc.rates.count) : Theme.t("Курсы ещё не загружены, нужен интернет"); dim: true; size: 13 }
        }
    }
    Panel {
        id: graph
        y: 278; width: main.width; height: parent.height - y
        title: Theme.t("График"); ico: "chart-line"
        actions: Txt { visible: view.error !== ""; text: view.error; color: Theme.warn; size: 13; width: Math.min(implicitWidth, 260); elide: Text.ElideRight; anchors.verticalCenter: parent.verticalCenter }
        Item {
            anchors.fill: parent
            RowLayout {
                id: fn
                width: parent.width; spacing: 8
                Txt { text: "y ="; mono: true; size: 16 }
                Field { id: formula; Layout.fillWidth: true; mono: true; text: "sin(x) * x / 2"; placeholderText: "sin(x) * x / 2"; onTextEdited: Qt.callLater(view.fit) }
                Repeater {
                    model: ["x^2 - 4", "1 / x", "exp(-x^2)"]
                    Btn { required property string modelData; small: true; mono: true; text: modelData; onClicked: { formula.text = modelData; Qt.callLater(view.fit) } }
                }
                IconBtn { ico: "corners-out"; hint: Theme.t("Вернуть вид"); onClicked: view.fit() }
            }
            Rectangle {
                y: fn.height + 10; width: parent.width; height: parent.height - y
                radius: 8; color: "#0b0d17"; border.color: Theme.line
                GraphView {
                    id: view
                    anchors.fill: parent; anchors.margins: 1
                    expression: formula.text; color: Theme.accent
                    cursor: over.hovered && !drag.active ? over.point.position.x : -1
                    onWidthChanged: Qt.callLater(fit)
                    onHeightChanged: Qt.callLater(fit)
                    HoverHandler { id: over; cursorShape: drag.active ? Qt.ClosedHandCursor : Qt.CrossCursor }
                    DragHandler {
                        id: drag
                        target: null
                        property point last
                        onActiveChanged: last = Qt.point(0, 0)
                        onActiveTranslationChanged: { view.pan(activeTranslation.x - last.x, activeTranslation.y - last.y); last = Qt.point(activeTranslation.x, activeTranslation.y) }
                    }
                    WheelHandler { onWheel: e => view.zoom(Math.pow(1.0015, -e.angleDelta.y), e.x, e.y) }
                }
            }
        }
    }
    Panel {
        id: ex
        x: main.width + 16; y: 278; width: parent.width - x
        title: Theme.t("Что умеет"); ico: "lightbulb"
        Flow {
            width: parent.width; spacing: 6
            Repeater {
                model: ["150 usd in uah", Theme.t("15% от 2400"), "2400 + 20%", "72 kg to lb", "180 cm to ft", Theme.t("5 миль в км"), "36.6 c to f", "1.5 gb to mb", "100 mbit/s in mb/s", "0xff + 0b1010", Theme.t("255 в hex"), "sqrt(2) * 10^3", Theme.t("90 мин в ч"), "2^64"]
                Btn { required property string modelData; small: true; mono: true; text: modelData; onClicked: input.text = modelData }
            }
        }
    }
    Panel {
        x: ex.x; y: ex.y + ex.height + 16; width: ex.width; height: parent.height - y
        title: Theme.t("Недавнее"); ico: "clock-counter-clockwise"
        Item {
            anchors.fill: parent
            Txt { visible: !App.calc.history.length; text: Theme.t("Здесь появятся посчитанные примеры."); dim: true; width: parent.width; wrapMode: Text.Wrap }
            Rows {
                id: hist
                anchors.fill: parent
                model: App.calc.history
                delegate: Rectangle {
                    required property var modelData
                    width: hist.width; height: 46; radius: 7; color: h.hovered ? Theme.fade(Theme.text, 0.05) : "transparent"
                    HoverHandler { id: h; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: App.copy(modelData.out) }
                    Txt { x: 8; y: 4; text: modelData["in"]; dim: true; size: 13; mono: true; width: parent.width - 16; elide: Text.ElideRight }
                    Txt { x: 8; y: 22; text: modelData.out; bold: true; width: parent.width - 16; elide: Text.ElideRight }
                }
            }
        }
    }
    Component.onCompleted: input.forceActiveFocus()
}
