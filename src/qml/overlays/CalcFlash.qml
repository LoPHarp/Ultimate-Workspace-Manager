import QtQuick
import Uwm.Core

// The result of the instant calculation, two seconds near the cursor.
Window {
    id: w
    property string expression
    property string result
    property bool ok: true
    width: Math.min(620, Math.max(a.implicitWidth, b.implicitWidth) + 78); height: 74
    flags: Qt.ToolTip | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.WindowDoesNotAcceptFocus | Qt.WindowTransparentForInput
    color: "transparent"
    Connections {
        target: App.calc
        function onFlash(expression, result, ok) {
            w.expression = expression; w.result = result; w.ok = ok
            const s = App.screenAtCursor(), c = App.cursor()
            w.x = Math.min(Math.max(s.x + 8, c.x - w.width / 2), s.x + s.width - w.width - 8)
            w.y = c.y - w.height - 22 < s.y ? c.y + 26 : c.y - w.height - 22
            w.show(); away.restart()
        }
    }
    Timer { id: away; interval: 2400; onTriggered: w.hide() }
    Rectangle {
        anchors.fill: parent; radius: 12; color: "#f20c0e18"; border.color: w.ok ? Theme.accent : Theme.warn
        Icon { x: 17; name: w.ok ? "calculator" : "warning"; size: 26; color: w.ok ? Theme.accentText : Theme.warn; anchors.verticalCenter: parent.verticalCenter }
        Column {
            x: 58; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 72
            Txt { id: a; text: w.expression; dim: true; size: 13; mono: true; width: Math.min(implicitWidth, 540); elide: Text.ElideRight }
            Txt { id: b; text: w.result; bold: true; size: w.ok ? 21 : 15; width: Math.min(implicitWidth, 540); elide: Text.ElideRight }
        }
    }
}
