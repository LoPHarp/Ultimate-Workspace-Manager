import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Uwm.Core

Sheet {
    id: page
    moduleId: "audio"
    property bool shown: false
    onShownChanged: App.audio.setWatching(shown)
    Component.onCompleted: App.audio.setWatching(shown)

    actions: [
        Toggle { text: Theme.t("Расширенные настройки"); visible: App.audio.ready; checked: App.audio.studio; onToggled: App.audio.studio = checked; anchors.verticalCenter: parent.verticalCenter },
        HotkeyHint { action: "output"; text: Theme.t("Следующий выход"); anchors.verticalCenter: parent.verticalCenter }
    ]

    Empty {
        visible: !App.audio.ready
        ico: "speaker-slash"; title: Theme.t("Звуковой сервер не отвечает"); hint: App.audio.error
    }

    component Device: Rectangle {
        id: dev
        property var info
        property bool input: false
        width: parent.width; height: 66; radius: 9
        color: info.isDefault ? Theme.accentSoft : hov.hovered ? Theme.panelAlt : "#0e101a"
        border.color: info.isDefault ? Theme.accentLine : Theme.line
        HoverHandler { id: hov }
        Icon { x: 13; y: 10; name: dev.input ? "microphone" : dev.info.headphones ? "headphones" : "speaker-high"; size: 21; filled: dev.info.isDefault; color: dev.info.isDefault ? Theme.accentText : Theme.muted }
        Txt { x: 45; y: 8; text: dev.info.name; bold: dev.info.isDefault; width: parent.width - 170; elide: Text.ElideRight }
        Item {
            anchors.right: parent.right; anchors.rightMargin: 12; y: 6; width: 108; height: 26
            Txt { visible: dev.info.isDefault; anchors.right: parent.right; text: Theme.t("Сейчас здесь"); color: Theme.good; size: 13; height: parent.height }
            Btn { visible: !dev.info.isDefault; anchors.right: parent.right; small: true; height: 26; text: Theme.t("Включить"); onClicked: dev.input ? App.audio.useInput(dev.info.id) : App.audio.useOutput(dev.info.id) }
        }
        RowLayout {
            x: 38; y: 35; width: parent.width - 50; spacing: 8
            IconBtn { ico: dev.info.muted ? "speaker-slash" : "speaker-low"; size: 26; tint: dev.info.muted ? Theme.warn : Theme.muted; hint: dev.info.muted ? Theme.t("Включить звук") : Theme.t("Без звука"); onClicked: App.audio.setMuted(dev.info.id, dev.input, !dev.info.muted) }
            Slide { Layout.fillWidth: true; from: 0; to: 100; value: dev.info.volume; tint: dev.info.muted ? "#5b638a" : Theme.accent; onMoved: App.audio.setVolume(dev.info.id, dev.input, Math.round(value)) }
            Txt { text: dev.info.volume + "%"; size: 13; dim: true; Layout.preferredWidth: 38; horizontalAlignment: Text.AlignRight }
        }
    }

    Scroller {
        id: left
        visible: App.audio.ready && !App.audio.studio
        width: Math.round(parent.width * 0.42); height: parent.height
        Panel {
            width: parent.width; title: Theme.t("Куда играть"); ico: "speaker-high"
            Column { width: parent.width; spacing: 8; Repeater { model: App.audio.outputs; Device { required property var modelData; info: modelData } } }
        }
        Panel {
            width: parent.width; title: Theme.t("Громкость программ"); ico: "sliders-horizontal"
            Column {
                width: parent.width; spacing: 6
                Txt { visible: !App.audio.players.length; text: Theme.t("Сейчас ничего не звучит. Включите музыку или видео, программа появится здесь."); dim: true; width: parent.width; wrapMode: Text.Wrap }
                Repeater {
                    model: App.audio.players
                    RowLayout {
                        required property var modelData
                        width: parent.width; spacing: 10
                        Image { source: "image://app/" + encodeURIComponent([modelData.icon, modelData.binary, "audio-x-generic"].join("|")); sourceSize: Qt.size(24, 24) }
                        Txt { text: modelData.app; Layout.preferredWidth: 120; elide: Text.ElideRight }
                        Slide { Layout.fillWidth: true; from: 0; to: 150; value: modelData.volume; onMoved: App.audio.setStreamVolume(modelData.index, false, Math.round(value)) }
                        Txt { text: modelData.volume + "%"; dim: true; size: 13; Layout.preferredWidth: 40; horizontalAlignment: Text.AlignRight }
                    }
                }
            }
        }
        Panel {
            width: parent.width; title: Theme.t("Какой микрофон"); ico: "microphone"
            Column { width: parent.width; spacing: 8; Repeater { model: App.audio.inputs; Device { required property var modelData; info: modelData; input: true } } }
        }
    }

    // the studio view unfolds over the simple one
    Loader {
        anchors.fill: parent
        active: App.audio.ready && App.audio.studio
        sourceComponent: Studio {
            transformOrigin: Item.TopRight
            NumberAnimation on scale { from: 0.93; to: 1; duration: Theme.motion ? 420 : 0; easing.type: Easing.OutBack }
            NumberAnimation on opacity { from: 0; to: 1; duration: Theme.motion ? 300 : 0 }
        }
    }

    Panel {
        visible: App.audio.ready && !App.audio.studio
        x: left.width + 16; width: parent.width - x; height: parent.height
        title: Theme.t("Чистый микрофон"); ico: "waveform"
        actions: Toggle { enabled: App.audio.cleanWay !== "needs"; checked: App.audio.cleanMic; onToggled: App.audio.cleanMic = checked }
        Item {
            anchors.fill: parent
            Note {
                id: about
                width: parent.width
                text: App.audio.cleanWay === "needs" ? Theme.t("В Windows голос чистит бесплатная программа Equalizer APO. Поставьте её, отметьте в ней свой микрофон, и пресеты начнут работать во всех программах.")
                    : App.audio.cleanWay === "apo" ? Theme.t("Пресет уходит в Equalizer APO и сразу действует во всех программах. Ваши настройки в config.txt остаются.")
                    : App.audio.cleanMic ? Theme.t("В Discord, Telegram и браузере выберите микрофон «UWM Clean Mic». Он уже без шума и с нужной громкостью.")
                                         : Theme.t("Включите, и в системе появится второй микрофон, «UWM Clean Mic»: тот же голос, но без вентилятора, клавиатуры и гула.")
            }
            Rectangle {
                id: scope
                y: about.height + 12; width: parent.width; height: Math.max(120, parent.height - y - knobs.height - 16); radius: 9
                color: "#0b0d17"; border.color: Theme.line; clip: true
                PlotView {
                    anchors.fill: parent; anchors.margins: 1; anchors.topMargin: 38
                    values: App.audio.meter.after || []
                    second: App.audio.meter.before || []
                    color: Theme.accentText; secondColor: "#45c8e0"
                    low: -84; high: -2
                }
                Row {
                    x: 14; y: 10; spacing: 16
                    Row { spacing: 6; Rectangle { width: 14; height: 3; radius: 1.5; color: "#45c8e0"; anchors.verticalCenter: parent.verticalCenter } Txt { text: Theme.t("до"); dim: true; size: 13 } }
                    Row { spacing: 6; Rectangle { width: 14; height: 3; radius: 1.5; color: Theme.accentText; anchors.verticalCenter: parent.verticalCenter } Txt { text: Theme.t("после"); size: 13 } }
                }
                Row {
                    anchors.right: parent.right; anchors.rightMargin: 14; y: 8; spacing: 6
                    visible: App.audio.cleanMic && App.audio.cleanWay === "virtual"
                    Lamp { state_: App.audio.meter.open ? "on" : "off"; anchors.verticalCenter: parent.verticalCenter }
                    Txt { text: App.audio.meter.open ? Theme.t("Голос слышно") : Theme.t("Тишина, микрофон закрыт"); size: 13; anchors.verticalCenter: parent.verticalCenter }
                }
                Txt { visible: !App.audio.cleanMic && App.audio.cleanWay === "virtual"; anchors.centerIn: parent; dim: true; text: Theme.t("Здесь будет спектр голоса") }
                Txt { visible: App.audio.cleanWay === "apo"; anchors.centerIn: parent; dim: true; text: Theme.t("Голос обрабатывает сама Windows, спектра здесь нет") }
                Btn { visible: App.audio.cleanWay === "needs"; anchors.centerIn: parent; ico: "download-simple"; text: Theme.t("Открыть страницу Equalizer APO"); onClicked: App.openPath("https://sourceforge.net/projects/equalizerapo/") }
            }
            Column {
                id: knobs
                anchors.bottom: parent.bottom
                width: parent.width; spacing: 11
                Row {
                    width: parent.width; spacing: 8
                    Presets { width: parent.width - 36 - autoBtn.width - 16 }
                    Btn { id: autoBtn; small: true; ico: "magic-wand"; text: Theme.t("Настроить само"); visible: App.audio.cleanWay === "virtual"; hint: Theme.t("Послушает комнату и голос и выставит порог, сжатие и усиление"); onClicked: App.audio.startAuto() }
                    IconBtn { ico: "arrow-counter-clockwise"; size: 30; hint: Theme.t("Вернуть заводские настройки пресета"); onClicked: App.audio.resetPreset() }
                }
                AutoSetup { width: parent.width }
                component Knob: Column {
                    property string label
                    property string key
                    property real from: -12
                    property real to: 12
                    property real zero: 0
                    property string unit: " dB"
                    property var show: v => (v > 0 && from < 0 ? "+" : "") + (Math.round(v * 10) / 10) + unit
                    readonly property real v: App.audio.mic[key] || 0
                    Layout.fillWidth: true
                    Layout.preferredWidth: 100
                    spacing: 1
                    Row { width: parent.width; Txt { text: label; size: 13; dim: true; width: parent.width - val.width; elide: Text.ElideRight } Txt { id: val; text: show(v); size: 13 } }
                    Slide { width: parent.width; from: parent.from; to: parent.to; zero: parent.zero; value: parent.v; onMoved: App.audio.tune(key, value) }
                }
                GridLayout {
                    width: parent.width; columns: 3; columnSpacing: 22; rowSpacing: 8
                    Knob { label: Theme.t("Усиление"); key: "gainDb"; from: 0; to: 30 }
                    Knob { label: Theme.t("Порог тишины"); key: "gateDb"; from: -90; to: -20; zero: -90; show: v => v <= -89 ? Theme.t("нет") : Math.round(v) + " dB" }
                    Knob { label: Theme.t("Срез гула"); key: "lowCutHz"; from: 0; to: 250; unit: " Hz"; show: v => v < 5 ? Theme.t("нет") : Math.round(v) + " Hz" }
                    Knob { label: Theme.t("Низкие"); key: "bassDb" }
                    Knob { label: Theme.t("Средние"); key: "midDb" }
                    Knob { label: Theme.t("Высокие"); key: "trebleDb" }
                }
                RowLayout {
                    width: parent.width; spacing: 22
                    Knob { label: Theme.t("Ровная громкость"); key: "compress"; from: 0; to: 1; show: v => Math.round(v * 100) + "%" }
                    Toggle { text: Theme.t("Убирать шум нейросетью"); enabled: App.audio.denoiser; checked: !!App.audio.mic.denoise; onToggled: App.audio.tune("denoise", checked) }
                }
                Rectangle { width: parent.width; height: 1; color: Theme.line }
                Toggle { text: Theme.t("Менять пресет под программу, которая слушает микрофон"); width: parent.width; checked: App.audio.autoPreset; onToggled: App.audio.autoPreset = checked }
                Flow {
                    width: parent.width; spacing: 8
                    Repeater {
                        model: App.audio.rules
                        Rectangle {
                            required property var modelData
                            required property int index
                            width: r.implicitWidth + 16; height: 34; radius: 8; color: Theme.panelAlt; border.color: Theme.line
                            Row {
                                id: r; x: 10; height: parent.height; spacing: 6
                                Txt { text: modelData.app; height: parent.height }
                                Icon { name: "arrow-right"; size: 13; color: Theme.muted; anchors.verticalCenter: parent.verticalCenter }
                                Txt { text: Theme.t((App.audio.presets.find(p => p.id === modelData.preset) || {}).name || "?"); color: Theme.accentText; height: parent.height }
                                IconBtn { ico: "x"; size: 24; hint: Theme.t("Убрать правило"); anchors.verticalCenter: parent.verticalCenter; onClicked: App.audio.removeRule(index) }
                            }
                        }
                    }
                    Field { id: newApp; width: 170; height: 34; placeholderText: Theme.t("Программа, Enter"); onAccepted: if (text.trim()) { App.audio.addRule(text.trim(), App.audio.preset); text = "" } }
                    Btn { small: true; height: 34; ico: "windows-logo"; text: "Equalizer APO"; hint: Theme.t("Скопировать этот пресет как config.txt для Equalizer APO в Windows"); onClicked: App.copy(App.audio.apoConfig()) }
                }
            }
        }
    }
}
