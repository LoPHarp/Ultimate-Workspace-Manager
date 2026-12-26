import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Uwm.Core

Sheet {
    id: page
    moduleId: "discord"
    readonly property var a: App.discord.activity
    readonly property string state_: App.discord.state
    readonly property var verbs: ({ 0: Theme.t("Играет в"), 2: Theme.t("Слушает"), 3: Theme.t("Смотрит"), 5: Theme.t("Соревнуется в") })
    property real now: Date.now() / 1000
    Timer { interval: 1000; running: page.visible; repeat: true; onTriggered: page.now = Date.now() / 1000 }
    function span() { const s = Math.max(0, Math.floor(now - App.discord.startedAt)), p = n => String(n).padStart(2, "0"); return (s >= 3600 ? Math.floor(s / 3600) + ":" : "") + p(Math.floor(s / 60) % 60) + ":" + p(s % 60) }

    actions: Toggle { text: Theme.t("Показывать в Discord"); width: 220; checked: App.discord.enabled; onToggled: App.discord.enabled = checked; anchors.verticalCenter: parent.verticalCenter }

    // How others see it
    Panel {
        id: card
        width: 350; height: parent.height
        title: Theme.t("Так видят другие"); ico: "eye"
        Item {
            anchors.fill: parent
            Rectangle {
                width: parent.width; height: body.height + 118; radius: 12; color: "#1b1c24"; clip: true
                Rectangle { width: parent.width; height: 66; radius: 12; gradient: Gradient { orientation: Gradient.Horizontal; GradientStop { position: 0; color: Theme.accent } GradientStop { position: 1; color: Theme.accent2 } } Rectangle { y: 40; width: parent.width; height: 26; color: "#1b1c24" } }
                Rectangle { x: 16; y: 14; width: 62; height: 62; radius: 31; color: "#1b1c24"; Rectangle { anchors.centerIn: parent; width: 52; height: 52; radius: 26; color: Theme.panelAlt; Txt { anchors.centerIn: parent; text: "L"; head: true; size: 24 } }
                    Rectangle { x: 42; y: 42; width: 17; height: 17; radius: 8.5; color: "#1b1c24"; Rectangle { anchors.centerIn: parent; width: 11; height: 11; radius: 5.5; color: Theme.good } } }
                Column {
                    id: body
                    x: 16; y: 84; width: parent.width - 32; spacing: 12
                    Txt { text: App.discord.user || App.nick; bold: true; size: 18; color: "#ffffff" }
                    Rectangle {
                        width: parent.width; height: act.height + 24; radius: 9; color: "#25262f"
                        Column {
                            id: act
                            x: 13; y: 12; width: parent.width - 26; spacing: 9
                            Txt { text: (page.verbs[page.a.type || 0]) + " " + (page.a.name || "…"); size: 12; bold: true; width: parent.width; elide: Text.ElideRight; color: "#c9cbd6" }
                            Row {
                                spacing: 12
                                Rectangle { width: 62; height: 62; radius: 8; color: Theme.accentSoft; border.color: Theme.accentLine; Txt { anchors.centerIn: parent; text: (page.a.name || "?").slice(0, 1).toUpperCase(); head: true; size: 30; color: Theme.accentText } }
                                Column {
                                    width: act.width - 74; spacing: 1
                                    Txt { text: page.a.name || ""; bold: true; width: parent.width; elide: Text.ElideRight; color: "#ffffff" }
                                    Txt { text: page.a.details || ""; size: 13; width: parent.width; elide: Text.ElideRight; color: "#dcdee8"; visible: text !== "" }
                                    Txt { text: (page.a.state || "") + (page.a.party && page.a.partyMax ? " (" + page.a.party + "/" + page.a.partyMax + ")" : ""); size: 13; width: parent.width; elide: Text.ElideRight; color: "#dcdee8"; visible: text !== "" }
                                    Txt { visible: page.a.timer !== false; text: page.span(); size: 13; mono: true; color: Theme.good }
                                }
                            }
                            Rectangle { visible: !!page.a.button && !!page.a.url; width: parent.width; height: 32; radius: 6; color: "#3b3d49"; Txt { anchors.centerIn: parent; text: page.a.button || ""; size: 13; color: "#ffffff" } }
                        }
                    }
                }
            }
            Column {
                anchors.bottom: parent.bottom; width: parent.width; spacing: 10
                Note {
                    width: parent.width
                    ico: page.state_ === "ready" ? "check-circle" : page.state_ === "off" ? "info" : "warning"
                    tint: page.state_ === "ready" ? Theme.good : page.state_ === "off" ? Theme.muted : page.state_ === "refused" ? Theme.bad : Theme.warn
                    text: page.state_ === "ready" ? Theme.t("Discord принял активность. Кнопку в профиле видят только другие, вы сами её не увидите.")
                        : page.state_ === "noid" ? Theme.t("Нужен бесплатный ID приложения: откройте портал Discord, нажмите New Application и скопируйте Application ID сюда.")
                        : page.state_ === "noclient" || page.state_ === "connecting" ? Theme.t("Discord не запущен. Подключусь сам, как только он откроется.")
                        : page.state_ === "refused" ? Theme.t("Discord отказал. Проверьте ID приложения.")
                        : Theme.t("Выключено: в вашем профиле ничего не показывается.")
                }
                RowLayout {
                    width: parent.width
                    Field { Layout.fillWidth: true; mono: true; ico: "identification-badge"; placeholderText: "Application ID"; text: App.discord.clientId; inputMethodHints: Qt.ImhDigitsOnly; onEditingFinished: App.discord.clientId = text }
                    IconBtn { size: 36; ico: "arrow-square-out"; hint: Theme.t("Открыть портал Discord"); onClicked: App.openPath("https://discord.com/developers/applications") }
                }
            }
        }
    }

    Panel {
        x: card.width + 16; width: parent.width - x; height: form.height + 62
        title: Theme.t("Что показывать"); ico: "pencil-simple"
        actions: Btn { small: true; ico: "bookmark-simple"; text: Theme.t("В библиотеку"); onClicked: App.discord.keep() }
        id: edit
        GridLayout {
            id: form
            width: parent.width; columns: 2; columnSpacing: 14; rowSpacing: 10
            Seg {
                Layout.columnSpan: 2
                options: [{ id: 0, text: Theme.t("Играет"), ico: "game-controller" }, { id: 2, text: Theme.t("Слушает"), ico: "music-notes" }, { id: 3, text: Theme.t("Смотрит"), ico: "television" }, { id: 5, text: Theme.t("Соревнуется"), ico: "trophy" }]
                value: page.a.type || 0
                onPicked: id => App.discord.set("type", id)
            }
            component In: Field {
                property string key
                Layout.fillWidth: true
                text: page.a[key] || ""
                onTextEdited: App.discord.set(key, text)
            }
            In { key: "name"; placeholderText: Theme.t("Название: любая игра или занятие"); Layout.columnSpan: 2; font.pixelSize: 16; implicitHeight: 42 }
            In { key: "details"; placeholderText: Theme.t("Первая строка") }
            In { key: "state"; placeholderText: Theme.t("Вторая строка") }
            In { key: "button"; placeholderText: Theme.t("Надпись на кнопке") }
            In { key: "url"; placeholderText: Theme.t("Ссылка кнопки, https://…") }
            Flow {
                Layout.columnSpan: 2; Layout.fillWidth: true; spacing: 14
                Toggle { text: Theme.t("Таймер"); checked: page.a.timer !== false; onToggled: App.discord.set("timer", checked) }
                Btn { small: true; text: Theme.t("С нуля"); onClicked: App.discord.restartTimer(0) }
                Btn { small: true; text: Theme.t("Уже 8 часов"); onClicked: App.discord.restartTimer(8 * 60 + 17) }
                // any time that has "already passed": hours, or hours:minutes
                Row {
                    spacing: 8
                    Txt { text: Theme.t("Уже прошло"); size: 13; dim: true; height: 30 }
                    Field {
                        id: days
                        width: 58; height: 30; mono: true; placeholderText: "0"; inputMethodHints: Qt.ImhDigitsOnly
                        onTextEdited: wrong = false
                        onAccepted: passed.apply()
                    }
                    Txt { text: Theme.t("дн."); size: 13; dim: true; height: 30 }
                    Field {
                        id: passed
                        width: 92; height: 30; mono: true; placeholderText: Theme.t("ч:мм")
                        onTextEdited: wrong = false
                        onAccepted: apply()
                        // either of the two fields may stay empty
                        function apply() {
                            const d = /^\s*(\d{0,4})\s*$/.exec(days.text)
                            const m = /^\s*(?:(\d{1,5})(?:\s*[:.]\s*([0-5]?\d))?)?\s*$/.exec(text)
                            days.wrong = !d
                            wrong = !m
                            if (d && m && (days.text.trim() || text.trim())) App.discord.restartTimer((Number(d[1]) * 24 + Number(m[1] || 0)) * 60 + Number(m[2] || 0))
                        }
                    }
                    Btn { small: true; text: Theme.t("Поставить"); enabled: passed.text !== "" || days.text !== ""; onClicked: passed.apply() }
                }
                Toggle { text: Theme.t("Менять подпись вместе с профилем"); checked: App.discord.follow; onToggled: App.discord.follow = checked }
            }
        }
    }
    Panel {
        x: edit.x; width: edit.width; y: edit.height + 14; height: parent.height - y
        title: Theme.t("Библиотека"); ico: "books"
        GridView {
            id: lib
            anchors.fill: parent; clip: true
            cellWidth: width / Math.max(1, Math.floor(width / 210)); cellHeight: 78
            model: App.discord.library
            ScrollBar.vertical: Bar {}
            delegate: Item {
                id: tile
                required property var modelData
                required property int index
                width: lib.cellWidth; height: lib.cellHeight
                Rectangle {
                    anchors.fill: parent; anchors.rightMargin: 8; anchors.bottomMargin: 8; radius: 9
                    readonly property bool on: page.a.name === tile.modelData.name
                    color: on ? Theme.accentSoft : hov.hovered ? Theme.panelAlt : "#0e101a"
                    border.color: on ? Theme.accentLine : Theme.line
                    HoverHandler { id: hov; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: App.discord.use(tile.index) }
                    Column {
                        x: 13; width: parent.width - 46; anchors.verticalCenter: parent.verticalCenter; spacing: 2
                        Txt { text: tile.modelData.name; bold: true; width: parent.width; elide: Text.ElideRight }
                        Txt { text: tile.modelData.details || ""; dim: true; size: 13; width: parent.width; elide: Text.ElideRight }
                    }
                    IconBtn { visible: hov.hovered; anchors.right: parent.right; anchors.rightMargin: 4; y: 4; size: 26; ico: "x"; hint: Theme.t("Убрать из библиотеки"); onClicked: App.discord.forget(tile.index) }
                }
            }
        }
    }
}
