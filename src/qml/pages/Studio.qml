import QtQuick
import QtQuick.Layouts
import QtQuick.Shapes
import Uwm.Core

// The microphone as in a studio program: an equalizer curve to drag, a gate, a compressor and meters.
Item {
    id: st
    readonly property var mic: App.audio.mic
    readonly property bool live: App.audio.cleanMic && App.audio.cleanWay === "virtual"

    component Knob: Column {
        property string label
        property string key
        property real from: 0
        property real to: 1
        property real zero: from
        property var show: v => Math.round(v)
        readonly property real v: st.mic[key] || 0
        width: parent.width; spacing: 0
        Row { width: parent.width; Txt { text: label; size: 13; dim: true; width: parent.width - val.width; elide: Text.ElideRight } Txt { id: val; text: show(v); size: 13 } }
        Slide { width: parent.width; from: parent.from; to: parent.to; zero: parent.zero; value: parent.v; onMoved: App.audio.tune(key, value) }
    }
    component Meter: Column {
        property string label
        property real level: 0          // 0..1
        property color tint: Theme.good
        property real held: 0
        onLevelChanged: held = Math.max(level, held - 0.012)
        spacing: 6
        Rectangle {
            width: 16; height: st.graphHeight - 24; radius: 4; color: "#0b0d17"; border.color: Theme.line
            anchors.horizontalCenter: parent.horizontalCenter
            Column {
                x: 3; anchors.bottom: parent.bottom; anchors.bottomMargin: 3; spacing: 2
                Repeater {
                    model: Math.max(1, Math.floor((st.graphHeight - 30) / 7))
                    Rectangle {
                        required property int index
                        readonly property int count: Math.max(1, Math.floor((st.graphHeight - 30) / 7))
                        readonly property real at: (count - index) / count
                        width: 10; height: 5; radius: 1
                        color: at <= level ? (at > 0.9 ? Theme.bad : at > 0.75 ? Theme.warn : tint) : Math.abs(at - held) < 0.6 / count && held > 0.02 ? Theme.text : "#1a1e30"
                    }
                }
            }
        }
        Txt { text: label; size: 12; dim: true; anchors.horizontalCenter: parent.horizontalCenter }
    }
    function lit(db) { return Math.max(0, Math.min(1, (db + 60) / 60)) }
    readonly property real graphHeight: Math.max(180, height - top.height - auto.height - modules.height - (auto.visible ? 36 : 24))

    ColumnLayout {
        anchors.fill: parent
        spacing: 12
        RowLayout {
            id: top
            Layout.fillWidth: true; spacing: 12
            Presets { Layout.fillWidth: true }
            Btn { kind: "primary"; ico: "magic-wand"; text: Theme.t("Настроить само"); enabled: App.audio.cleanWay === "virtual" && !auto.listening; hint: Theme.t("Послушает комнату и голос и выставит порог, сжатие и усиление"); onClicked: App.audio.startAuto() }
            IconBtn { ico: "arrow-counter-clockwise"; size: 36; hint: Theme.t("Вернуть заводские настройки пресета"); onClicked: App.audio.resetPreset() }
            Toggle { text: Theme.t("Чистый микрофон"); enabled: App.audio.cleanWay !== "needs"; checked: App.audio.cleanMic; onToggled: App.audio.cleanMic = checked }
        }
        AutoSetup { id: auto; Layout.fillWidth: true; Layout.preferredHeight: height }
        RowLayout {
            Layout.fillWidth: true; Layout.fillHeight: true; spacing: 14
            Rectangle {
                id: graph
                Layout.fillWidth: true; Layout.fillHeight: true
                radius: 10; color: "#0b0d17"; border.color: Theme.line; clip: true
                readonly property var freqs: Array.from({ length: 140 }, (_, i) => 20 * Math.pow(1000, i / 139))
                readonly property var curve: { st.mic; return App.audio.eqCurve(freqs) }
                function xOf(hz) { return Math.log(hz / 20) / Math.log(1000) * width }
                function hzAt(x) { return 20 * Math.pow(1000, Math.max(0, Math.min(1, x / width))) }
                function yOf(db) { return height / 2 - db / 18 * height / 2 }
                function dbAt(y) { return Math.max(-12, Math.min(12, (height / 2 - y) / (height / 2) * 18)) }

                PlotView {
                    anchors.fill: parent; anchors.margins: 1; grid: false
                    // the spectrum is drawn over the same 60 Hz..16 kHz as on the frequency axis
                    anchors.leftMargin: graph.xOf(60); anchors.rightMargin: graph.width - graph.xOf(16000)
                    values: st.live ? App.audio.meter.after || [] : []
                    color: Theme.fade(Theme.accent, 0.55)
                    low: -84; high: -2
                }
                Repeater {
                    model: [50, 100, 200, 500, 1000, 2000, 5000, 10000]
                    Item {
                        required property int modelData
                        x: Math.round(graph.xOf(modelData)); height: graph.height
                        Rectangle { width: 1; height: parent.height; color: Theme.fade(Theme.text, 0.07) }
                        Txt { x: 4; anchors.bottom: parent.bottom; anchors.bottomMargin: 4; size: 11; dim: true; text: modelData < 1000 ? modelData : modelData / 1000 + "k" }
                    }
                }
                Repeater {
                    model: [12, 6, 0, -6, -12]
                    Item {
                        required property int modelData
                        y: Math.round(graph.yOf(modelData)); width: graph.width
                        Rectangle { width: parent.width; height: 1; color: Theme.fade(Theme.text, modelData === 0 ? 0.2 : 0.07) }
                        Txt { x: 6; y: -16; size: 11; dim: true; text: (modelData > 0 ? "+" : "") + modelData }
                    }
                }
                Shape {
                    anchors.fill: parent
                    preferredRendererType: Shape.CurveRenderer
                    ShapePath {
                        strokeColor: Theme.fade(Theme.accent, 0.3); strokeWidth: 8; fillColor: "transparent"
                        PathPolyline { path: graph.freqs.map((hz, i) => Qt.point(graph.xOf(hz), graph.yOf(Math.max(-24, graph.curve[i] || 0)))) }
                    }
                    ShapePath {
                        strokeColor: Theme.accentText; strokeWidth: 2.5; fillColor: "transparent"
                        PathPolyline { path: graph.freqs.map((hz, i) => Qt.point(graph.xOf(hz), graph.yOf(Math.max(-24, graph.curve[i] || 0)))) }
                    }
                }
                Repeater {
                    model: [{ f: "lowCutHz", g: "", tint: "#45c8e0", name: "Срез гула", lo: 0, hi: 250 },
                            { f: "bassHz", g: "bassDb", tint: "#ffb84a", name: "Низкие", lo: 60, hi: 500 },
                            { f: "midHz", g: "midDb", tint: "#6fe07a", name: "Средние", lo: 300, hi: 5000 },
                            { f: "trebleHz", g: "trebleDb", tint: "#ff4d8f", name: "Высокие", lo: 2500, hi: 14000 }]
                    Rectangle {
                        id: dot
                        required property var modelData
                        readonly property real hz: Math.max(20, st.mic[modelData.f] || 0)
                        readonly property real db: modelData.g ? st.mic[modelData.g] || 0 : 0
                        x: graph.xOf(hz) - width / 2; y: graph.yOf(db) - height / 2
                        width: 22; height: 22; radius: 11
                        color: Theme.fade(modelData.tint, drag.pressed || drag.containsMouse ? 0.55 : 0.3)
                        border.color: modelData.tint; border.width: 2
                        Rectangle { anchors.centerIn: parent; width: 6; height: 6; radius: 3; color: "#ffffff" }
                        Txt {
                            anchors.horizontalCenter: parent.horizontalCenter; y: -20; size: 12
                            visible: drag.pressed || drag.containsMouse
                            text: Theme.t(dot.modelData.name) + ": " + Math.round(st.mic[dot.modelData.f] || 0) + " Hz" + (dot.modelData.g ? ", " + (Math.round(dot.db * 10) / 10) + " dB" : "")
                        }
                        MouseArea {
                            id: drag
                            anchors.fill: parent; anchors.margins: -6
                            hoverEnabled: true; cursorShape: Qt.SizeAllCursor; preventStealing: true
                            onPositionChanged: m => {
                                if (!pressed) return
                                const p = mapToItem(graph, m.x, m.y), d = dot.modelData
                                let hz = Math.round(Math.max(d.lo, Math.min(d.hi, graph.hzAt(p.x))))
                                if (d.f === "lowCutHz" && p.x < graph.xOf(30)) hz = 0
                                App.audio.tune(d.f, hz)
                                if (d.g) App.audio.tune(d.g, Math.round(graph.dbAt(p.y) * 2) / 2)
                            }
                            onWheel: w => { if (dot.modelData.f === "midHz") App.audio.tune("midQ", Math.max(0.3, Math.min(6, (st.mic.midQ || 0.9) * (w.angleDelta.y > 0 ? 1.2 : 1 / 1.2)))) }
                        }
                    }
                }
                Txt { anchors.right: parent.right; anchors.rightMargin: 12; y: 8; size: 12; dim: true; text: Theme.t("Тяните точки. Колесо на средней точке меняет ширину полосы.") }
            }
            Meter { label: Theme.t("вход"); level: st.live ? st.lit(App.audio.meter.in) : 0 }
            Meter { label: Theme.t("выход"); level: st.live ? st.lit(App.audio.meter.out) : 0 }
            Meter { label: Theme.t("сжатие"); level: st.live ? Math.min(1, (App.audio.meter.reduction || 0) / 18) : 0; tint: Theme.accent }
        }
        RowLayout {
            id: modules
            Layout.fillWidth: true; spacing: 14
            Panel {
                Layout.fillWidth: true; Layout.preferredWidth: 100; Layout.fillHeight: true
                title: Theme.t("Гейт: тишина между словами"); ico: "microphone-slash"
                actions: Lamp { state_: st.live && !!App.audio.meter.open ? "on" : "off" }
                Column {
                    width: parent.width; spacing: 6
                    Knob { label: Theme.t("Порог тишины"); key: "gateDb"; from: -90; to: -20; show: v => v <= -89 ? Theme.t("нет") : Math.round(v) + " dB" }
                    Knob { label: Theme.t("Держать открытым"); key: "gateHoldMs"; from: 0; to: 1000; show: v => Math.round(v) + " ms" }
                    Toggle { width: parent.width; text: Theme.t("Убирать шум нейросетью"); enabled: App.audio.denoiser; checked: !!st.mic.denoise; onToggled: App.audio.tune("denoise", checked) }
                }
            }
            Panel {
                Layout.fillWidth: true; Layout.preferredWidth: 130
                title: Theme.t("Компрессор: ровная громкость"); ico: "arrows-in-line-vertical"
                Row {
                    width: parent.width; spacing: 14
                    // what goes in (across) against what comes out (up)
                    Rectangle {
                        id: law
                        width: 118; height: 118; radius: 8; color: "#0b0d17"; border.color: Theme.line
                        readonly property real th: st.mic.compDb || 0
                        readonly property real slope: 1 - 0.75 * (st.mic.compress || 0)
                        function px(db) { return 4 + (db + 48) / 48 * 110 }
                        function py(db) { return 114 - (db + 48) / 48 * 110 }
                        Shape {
                            anchors.fill: parent; preferredRendererType: Shape.CurveRenderer
                            ShapePath { strokeColor: Theme.fade(Theme.text, 0.18); strokeWidth: 1; fillColor: "transparent"; startX: 4; startY: 114; PathLine { x: 114; y: 4 } }
                            ShapePath {
                                strokeColor: Theme.accentText; strokeWidth: 2.5; fillColor: "transparent"
                                startX: 4; startY: 114
                                PathLine { x: law.px(law.th); y: law.py(law.th) }
                                PathLine { x: 114; y: law.py(law.th - law.th * law.slope) }
                            }
                        }
                        Rectangle {
                            readonly property real db: Math.max(-48, Math.min(0, App.audio.meter.in || -90))
                            visible: st.live && !!App.audio.meter.open
                            width: 8; height: 8; radius: 4; color: "#ffffff"
                            x: law.px(db) - 4; y: law.py(db <= law.th ? db : law.th + (db - law.th) * law.slope) - 4
                        }
                    }
                    Column {
                        width: parent.width - law.width - 14; spacing: 2
                        Knob { label: Theme.t("Порог"); key: "compDb"; from: -48; to: 0; show: v => Math.round(v) + " dB" }
                        Knob { label: Theme.t("Степень"); key: "compress"; from: 0; to: 1; show: v => (1 / (1 - 0.75 * v)).toFixed(1) + " : 1" }
                        Knob { label: Theme.t("Атака"); key: "attackMs"; from: 0.2; to: 50; show: v => v.toFixed(1) + " ms" }
                        Knob { label: Theme.t("Спад"); key: "releaseMs"; from: 10; to: 500; show: v => Math.round(v) + " ms" }
                    }
                }
            }
            Panel {
                Layout.fillWidth: true; Layout.preferredWidth: 80; Layout.fillHeight: true
                title: Theme.t("Выход"); ico: "speaker-high"
                Column {
                    width: parent.width; spacing: 6
                    Knob { label: Theme.t("Усиление"); key: "gainDb"; from: 0; to: 30; show: v => "+" + Math.round(v) + " dB" }
                    Knob { label: Theme.t("Срез гула"); key: "lowCutHz"; from: 0; to: 250; show: v => v < 5 ? Theme.t("нет") : Math.round(v) + " Hz" }
                    Btn { small: true; ico: "windows-logo"; text: "Equalizer APO"; hint: Theme.t("Скопировать этот пресет как config.txt для Equalizer APO в Windows"); onClicked: App.copy(App.audio.apoConfig()) }
                }
            }
        }
    }
}
