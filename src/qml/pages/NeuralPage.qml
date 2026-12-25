import QtQuick
import QtQuick.Layouts
import Uwm.Core

Sheet {
    id: page
    moduleId: "neural"
    property bool shown: false
    property string tab: "play"
    onShownChanged: if (!shown) App.neural.running = false
    actions: Seg {
        value: page.tab
        options: [{ id: "play", text: Theme.t("Обучение"), ico: "graph" }, { id: "digits", text: Theme.t("Цифры"), ico: "pencil-line" }, { id: "chat", text: Theme.t("Чат на этом компьютере"), ico: "chat-circle-text" }]
        onPicked: id => { page.tab = id; if (id === "chat") App.neural.findModels() }
    }

    Item {
        visible: page.tab === "play"
        anchors.fill: parent
        Panel {
            id: map
            width: height - 46 + 0; height: Math.min(parent.height, parent.width * 0.44)
            title: Theme.t("Что видит сеть"); ico: "map-trifold"
            FieldView { width: parent.width; height: width; module: App.neural }
        }
        Panel {
            id: net
            x: map.width + 16; width: parent.width - x; height: map.height
            title: Theme.t("Нейроны и связи"); ico: "graph"
            actions: Txt { text: Theme.t("параметров: %1", App.neural.parameters); dim: true; size: 13; anchors.verticalCenter: parent.verticalCenter }
            Item {
                anchors.fill: parent
                NetView { width: parent.width; height: parent.height - 50; module: App.neural }
                Row {
                    anchors.bottom: parent.bottom; anchors.horizontalCenter: parent.horizontalCenter; spacing: 8
                    Repeater {
                        model: App.neural.hidden
                        Row {
                            required property var modelData
                            required property int index
                            spacing: 0
                            function set(n) { const h = App.neural.hidden.slice(); n < 1 ? h.splice(index, 1) : h[index] = n; App.neural.setHidden(h) }
                            IconBtn { size: 28; ico: "minus"; hint: Theme.t("Меньше нейронов"); onClicked: parent.set(modelData - 1) }
                            Txt { text: modelData; bold: true; width: 22; horizontalAlignment: Text.AlignHCenter; height: 28 }
                            IconBtn { size: 28; ico: "plus"; hint: Theme.t("Больше нейронов"); onClicked: parent.set(modelData + 1) }
                        }
                    }
                    Btn { small: true; height: 28; ico: "plus"; text: Theme.t("слой"); enabled: App.neural.hidden.length < 5; onClicked: App.neural.setHidden(App.neural.hidden.concat([8])) }
                }
            }
        }
        Panel {
            y: map.height + 16; width: parent.width; height: Math.max(120, parent.height - y)
            visible: parent.height - y > 90
            RowLayout {
                anchors.fill: parent; spacing: 22
                Column {
                    Layout.preferredWidth: 390; Layout.alignment: Qt.AlignTop; spacing: 10
                    Row {
                        spacing: 8
                        Btn { kind: "primary"; ico: App.neural.running ? "pause" : "play"; text: App.neural.running ? Theme.t("Пауза") : Theme.t("Учить"); onClicked: App.neural.running = !App.neural.running }
                        Btn { ico: "arrow-counter-clockwise"; text: Theme.t("Сначала"); onClicked: App.neural.reset() }
                    }
                    component Named: Row { property string name; property alias seg: hold.data; spacing: 0; Txt { text: parent.name; dim: true; size: 13; width: 84; height: 30 } Item { id: hold; width: childrenRect.width; height: 30 } }
                    Named { name: Theme.t("Рисунок"); seg: Seg { small: true; value: App.neural.data; options: [{ id: "spiral", text: Theme.t("спираль") }, { id: "circles", text: Theme.t("круги") }, { id: "moons", text: Theme.t("луны") }, { id: "xor", text: "XOR" }, { id: "islands", text: Theme.t("острова") }]; onPicked: id => App.neural.data = id } }
                    Named { name: Theme.t("Нейрон"); seg: Seg { small: true; value: App.neural.act; options: [{ id: 0, text: "tanh" }, { id: 1, text: "ReLU" }, { id: 2, text: "σ" }]; onPicked: id => App.neural.act = id } }
                    Named { name: Theme.t("Скорость"); seg: Seg { small: true; value: App.neural.rate; options: [{ id: 0.003, text: "0.003" }, { id: 0.01, text: "0.01" }, { id: 0.03, text: "0.03" }]; onPicked: id => App.neural.rate = id } }
                }
                Column {
                    Layout.preferredWidth: 150; Layout.alignment: Qt.AlignTop; spacing: 2
                    Txt { text: Math.round(App.neural.accuracy * 100) + "%"; head: true; size: 38; color: App.neural.accuracy > 0.95 ? Theme.good : "#ffffff" }
                    Txt { text: Theme.t("точек угадано"); dim: true; size: 13 }
                    Txt { text: Theme.t("шаг %1", App.neural.steps); dim: true; size: 13; mono: true }
                }
                Item {
                    Layout.fillWidth: true; Layout.fillHeight: true
                    PlotView { anchors.fill: parent; anchors.topMargin: 22; values: App.neural.curve; color: Theme.accentText }
                    Txt { text: Theme.t("Ошибка: %1", App.neural.loss.toFixed(3)); size: 13; dim: true }
                }
            }
        }
    }

    Item {
        visible: page.tab === "digits"
        anchors.fill: parent
        Panel {
            id: pad
            width: Math.min(parent.width * 0.45, parent.height); height: width + 46
            title: Theme.t("Нарисуйте цифру мышкой"); ico: "pencil-line"
            actions: Btn { small: true; ico: "eraser"; text: Theme.t("Стереть"); onClicked: ink.clear() }
            Rectangle {
                width: parent.width; height: parent.height; radius: 9; color: "#0b0d17"; border.color: Theme.line
                InkPad { id: ink; objectName: "ink"; anchors.fill: parent; anchors.margins: 1; module: App.neural; color: Qt.lighter(Theme.accent, 1.35) }
                Txt { visible: ink.blank; anchors.centerIn: parent; text: "0…9"; head: true; size: 60; color: "#262b42" }
            }
        }
        Panel {
            x: pad.width + 16; width: parent.width - x; height: pad.height
            title: Theme.t("Что думает сеть"); ico: "brain"
            Item {
                anchors.fill: parent
                Txt { id: big; text: App.neural.digit >= 0 ? App.neural.digit : "?"; head: true; size: 150; color: App.neural.digit >= 0 ? Theme.accentText : "#2a2f47"; x: 14; y: -6; height: 170 }
                Column {
                    x: 160; y: 34; width: parent.width - 170; spacing: 5
                    Txt { text: App.neural.digit >= 0 ? Theme.t("Уверенность %1%", Math.round((App.neural.chances[App.neural.digit] || 0) * 100)) : Theme.t("Жду рисунок"); bold: true; size: 18 }
                    Txt { width: parent.width; wrapMode: Text.Wrap; dim: true; size: 13; text: Theme.t("Сеть 784, 96, 48, 10 нейронов. Обучена этим же движком на 60 000 рукописных цифр, на проверке угадывает 98 из 100. Весит 79 КБ и лежит внутри программы.") }
                }
                Column {
                    y: 176; width: parent.width; spacing: Math.max(3, (parent.height - 176 - 10 * 22) / 10)
                    Repeater {
                        model: 10
                        Row {
                            required property int index
                            readonly property real p: App.neural.chances[index] || 0
                            spacing: 12
                            Txt { text: index; bold: App.neural.digit === index; width: 16; height: 22 }
                            Rectangle { width: big.parent.width - 96; height: 12; radius: 6; color: "#1a1d2e"; anchors.verticalCenter: parent.verticalCenter
                                Rectangle { width: Math.max(12, parent.width * parent.parent.p); height: 12; radius: 6; visible: parent.parent.p > 0.002; color: App.neural.digit === index ? Theme.accent : "#4b5378"; Behavior on width { NumberAnimation { duration: Theme.calm; easing.type: Easing.OutCubic } } } }
                            Txt { text: Math.round(p * 100) + "%"; mono: true; size: 13; dim: true; height: 22 }
                        }
                    }
                }
            }
        }
    }

    Item {
        visible: page.tab === "chat"
        anchors.fill: parent
        Panel {
            id: conn
            width: 300; height: parent.height
            title: Theme.t("Модель"); ico: "hard-drives"
            Item {
                anchors.fill: parent
                Column {
                    width: parent.width; spacing: 10
                    Txt { text: Theme.t("Адрес сервера"); dim: true; size: 13 }
                    Field { width: parent.width; mono: true; font.pixelSize: 13; text: App.neural.server; onEditingFinished: if (text !== App.neural.server) App.neural.server = text }
                    Btn { width: parent.width; ico: "arrows-clockwise"; text: Theme.t("Найти модели"); onClicked: App.neural.findModels() }
                    Note { visible: App.neural.chatError !== ""; width: parent.width; ico: "warning"; tint: Theme.warn; text: App.neural.chatError }
                    Repeater {
                        model: App.neural.models
                        Rectangle {
                            required property string modelData
                            readonly property bool on: App.neural.model === modelData
                            width: conn.width - 32; height: 38; radius: 8; color: on ? Theme.accentSoft : mh.hovered ? Theme.panelAlt : "transparent"; border.color: on ? Theme.accentLine : Theme.line
                            HoverHandler { id: mh; cursorShape: Qt.PointingHandCursor }
                            TapHandler { onTapped: App.neural.model = modelData }
                            Lamp { x: 8; state_: on ? "on" : "off"; anchors.verticalCenter: parent.verticalCenter }
                            Txt { x: 32; text: modelData; mono: true; size: 13; width: parent.width - 42; elide: Text.ElideRight; height: parent.height }
                        }
                    }
                }
                Note { anchors.bottom: parent.bottom; width: parent.width; ico: "lock"; text: Theme.t("Разговор не уходит с компьютера: модель работает у вас. Подойдут Ollama, LM Studio и llama.cpp.") }
            }
        }
        Panel {
            x: conn.width + 16; width: parent.width - x; height: parent.height
            title: Theme.t("Разговор"); ico: "chat-circle-text"
            actions: Btn { small: true; ico: "broom"; text: Theme.t("Начать заново"); enabled: App.neural.messages.length > 0; onClicked: App.neural.clearChat() }
            Item {
                anchors.fill: parent
                Empty { visible: !App.neural.messages.length; ico: "chat-circle-text"; title: App.neural.models.length ? Theme.t("Спросите что-нибудь") : Theme.t("Модель не подключена"); hint: App.neural.models.length ? App.neural.model : Theme.t("Запустите локальный сервер моделей и нажмите «Найти модели».") }
                Rows {
                    id: talk
                    width: parent.width; height: parent.height - 54; spacing: 10
                    model: App.neural.messages
                    reuseItems: false
                    onCountChanged: positionViewAtEnd()
                    onContentHeightChanged: positionViewAtEnd()
                    delegate: Item {
                        required property var modelData
                        readonly property bool mine: modelData.role === "user"
                        width: talk.width - 12; height: bubble.height
                        Rectangle {
                            id: bubble
                            anchors.right: mine ? parent.right : undefined
                            width: Math.min(msg.implicitWidth + 28, parent.width * 0.82); height: msg.height + 22; radius: 11
                            color: mine ? Theme.accentSoft : "#0e101a"; border.color: mine ? Theme.accentLine : Theme.line
                            TextEdit { id: msg; x: 14; y: 11; width: Math.min(implicitWidth, talk.width * 0.82 - 40); readOnly: true; selectByMouse: true; wrapMode: TextEdit.Wrap; textFormat: mine ? TextEdit.PlainText : TextEdit.MarkdownText; color: Theme.text; font.family: Theme.sans; font.pixelSize: 14; selectionColor: Theme.accent; text: modelData.content || "…" }
                        }
                    }
                }
                RowLayout {
                    anchors.bottom: parent.bottom; width: parent.width; spacing: 8
                    Field { id: ask; Layout.fillWidth: true; height: 42; Layout.preferredHeight: 42; enabled: App.neural.models.length > 0; placeholderText: Theme.t("Сообщение, Enter отправит"); onAccepted: { App.neural.ask(text); text = "" } }
                    Btn { Layout.preferredHeight: 42; kind: "primary"; ico: App.neural.answering ? "stop" : "paper-plane-right"; text: App.neural.answering ? Theme.t("Стоп") : Theme.t("Отправить"); enabled: App.neural.models.length > 0; onClicked: { if (App.neural.answering) App.neural.stop(); else { App.neural.ask(ask.text); ask.text = "" } } }
                }
            }
        }
    }
}
