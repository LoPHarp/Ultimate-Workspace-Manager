pragma Singleton
import QtQuick
import Uwm.Core

// Colours, type and motion of the whole program. The accent is the colour of the active
// profile: switching the profile repaints the room.
QtObject {
    id: theme

    readonly property color bg: "#0a0b14"
    readonly property color panel: "#11131f"
    readonly property color panelAlt: "#191c2c"
    readonly property color line: "#2a2f47"
    readonly property color text: "#e9ecff"
    readonly property color muted: "#9aa3c7"
    readonly property color good: "#3df08a"
    readonly property color warn: "#ffc14d"
    readonly property color bad: "#ff5468"

    property color accent: App.profiles.active.color || "#7d7bff"
    Behavior on accent { ColorAnimation { duration: 900; easing.type: Easing.InOutQuad } }
    // the same hue, light enough to be read as text
    readonly property color accentText: Qt.lighter(accent, 1.28)
    readonly property color accentSoft: Qt.rgba(accent.r, accent.g, accent.b, 0.14)
    readonly property color accentLine: Qt.rgba(accent.r, accent.g, accent.b, 0.45)

    // companion of the accent: cooler for cold colours, hotter for warm ones
    readonly property color accent2: {
        const h = accent.hslHue
        const to = h > 0.02 && h < 0.2 ? h - 0.075 : h > 0.8 ? h - 0.17 : h - 0.12
        return Qt.hsla((to + 1) % 1, 1, 0.62, 1)
    }

    readonly property string display: "Russo One"
    readonly property string sans: "Onest"
    readonly property string mono: "JetBrains Mono"

    readonly property bool motion: App.motion
    readonly property int quick: motion ? 130 : 0
    readonly property int calm: motion ? 260 : 0

    // Reading Lang.lang here makes every binding that calls t() follow the language.
    function t(ru, ...args) { return Lang.lang ? Lang.text(ru, args.map(String)) : "" }
    function n(count, one, few, many) {
        const c = Math.abs(count) % 100, d = c % 10
        const en = Lang.lang === "en"
        const form = en ? (count === 1 ? one : many) : c > 10 && c < 20 ? many : d === 1 ? one : d > 1 && d < 5 ? few : many
        return t(form, count)
    }
    function fade(c, a) { return Qt.rgba(c.r, c.g, c.b, a) }
    function lamp(state) { return state === "on" ? good : state === "warn" ? warn : state === "bad" ? bad : "#565d80" }
    function level(l) { return l === 1 ? good : l === 2 ? warn : l === 3 ? bad : accent }
}
