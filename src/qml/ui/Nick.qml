import QtQuick

// The signature: now and then one letter slips and comes back.
Row {
    id: nick
    property string word: "LoPHarp"
    property int size: 16
    Repeater {
        model: nick.word.length
        Item {
            id: cell
            required property int index
            property string wrong: ""
            width: letter.implicitWidth; height: letter.implicitHeight
            TextMetrics { id: letter; font.family: Theme.display; font.pixelSize: nick.size; text: nick.word[cell.index]; readonly property real implicitWidth: advanceWidth; readonly property real implicitHeight: nick.size * 1.3 }
            Text { visible: cell.wrong !== ""; x: 1.5; text: cell.wrong; font: letter.font; color: "#ff4d8f"; opacity: 0.8 }
            Text { text: cell.wrong || nick.word[cell.index]; font: letter.font; color: cell.wrong ? "#26d6e0" : Theme.text }
            Timer {
                running: Theme.motion && nick.visible
                repeat: true
                interval: 5000 + Math.random() * 14000
                onTriggered: { const s = "#%&@*/<>=+?!()[]{}|"; cell.wrong = s[Math.floor(Math.random() * s.length)]; back.start(); interval = 5000 + Math.random() * 14000 }
            }
            Timer { id: back; interval: 260; onTriggered: cell.wrong = "" }
        }
    }
}
