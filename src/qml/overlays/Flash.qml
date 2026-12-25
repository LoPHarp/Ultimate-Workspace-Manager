import QtQuick
import Uwm.Core

// A word near the cursor: the result of a calculation, or what a shortcut has just done
// while the main window is not in front.
Window {
    id: w
    property string expression
    property string result
    property bool ok: true
    property string ico: "calculator"
    property bool mainActive: false
    width: Math.min(620, Math.max(a.implicitWidth, b.implicitWidth) + 78); height: 74
    transientParent: null
    flags: Qt.ToolTip | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.WindowDoesNotAcceptFocus | Qt.WindowTransparentForInput
    color: "transparent"
    Connections {
        target: App.calc
        function onFlash(expression, result, ok) {
            w.ico = ok ? "calculator" : "warning"
            w.say(expression, result, ok)
        }
    }
    Connections {
        target: App
        function onToast(text, level) {
            if (w.mainActive) return
            w.ico = level >= 2 ? "warning" : "check-circle"
            w.say("", text, level < 2)
        }
    }
    function say(above, text, good) {
        w.expression = above; w.result = text; w.ok = good
        const s = App.screenAtCursor(), c = App.cursor()
        w.x = Math.min(Math.max(s.x + 8, c.x - w.width / 2), s.x + s.width - w.width - 8)
        w.y = c.y - w.height - 22 < s.y ? c.y + 26 : c.y - w.height - 22
        w.show(); away.restart()
    }
    Timer { id: away; interval: 2400; onTriggered: w.hide() }
    Rectangle {
        anchors.fill: parent; radius: 12; color: "#f20c0e18"; border.color: w.ok ? Theme.accent : Theme.warn
        Icon { x: 17; name: w.ico; size: 26; color: w.ok ? Theme.accentText : Theme.warn; anchors.verticalCenter: parent.verticalCenter }
        Column {
            x: 58; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 72
            Txt { id: a; visible: text !== ""; text: w.expression; dim: true; size: 13; mono: true; width: Math.min(implicitWidth, 540); elide: Text.ElideRight }
            Txt { id: b; text: w.result; bold: true; size: w.expression && w.ok ? 21 : 15; width: Math.min(implicitWidth, 540); elide: Text.ElideRight }
        }
    }
}
