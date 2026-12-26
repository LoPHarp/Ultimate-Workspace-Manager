import QtQuick

// A line that arrives as a wave of hex digits and turns into words, left to right.
Txt {
    id: c
    property string value
    property int delay: 0
    property real done: 1
    readonly property string hex: "0123456789ABCDEF"
    text: value
    onValueChanged: scramble()
    function scramble() {
        if (!Theme.motion) { text = Qt.binding(() => value); return }
        done = 0
        wait.restart()
    }
    function frame() {
        const head = Math.floor(done * (value.length + 6)) - 6
        let out = ""
        for (let i = 0; i < value.length; i++)
            out += i <= head || value[i] === " " ? value[i] : i <= head + 6 ? hex[Math.floor(Math.random() * 16)] : value[i]
        return out
    }
    Timer { id: wait; interval: c.delay + 1; onTriggered: run.restart() }
    Timer {
        id: run
        interval: 30; repeat: true
        onTriggered: {
            c.done = Math.min(1, c.done + 0.055)
            c.text = c.done < 1 ? c.frame() : Qt.binding(() => c.value)
            if (c.done >= 1) stop()
        }
    }
}
