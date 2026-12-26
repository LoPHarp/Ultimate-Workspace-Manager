import QtQuick
import Uwm.Core

// A show for a visitor: the modules go by one after another. It only reads the list of
// modules and draws; nothing of the person's data is on the screen and nothing is switched.
Rectangle {
    id: demo
    signal closed()
    color: "#090a12"
    focus: true

    readonly property var colours: ["#7d7bff", "#ffb84a", "#ff4d8f", "#5aa9ff", "#35d6c0", "#6fe07a", "#ff7a45", "#c06bff"]
    // the figure that belongs to each of these colours
    readonly property var figures: [0, 1, 2, 3, 4, 5, 6, 7]
    readonly property var modules: App.modules
    property int step: 0
    readonly property var now: modules[step % modules.length]
    property color accent: colours[step % 8]
    Behavior on accent { ColorAnimation { duration: 900; easing.type: Easing.InOutQuad } }
    property real clock: 0

    Component.onCompleted: { forceActiveFocus(); burst.restart() }
    onStepChanged: { name.scramble(); about.scramble(); burst.restart(); core.hit(0) }
    Keys.onEscapePressed: closed()
    MouseArea { anchors.fill: parent; hoverEnabled: true; onClicked: demo.closed() }
    NumberAnimation on opacity { from: 0; to: 1; duration: 500 }
    Timer { running: true; repeat: true; interval: 2600; onTriggered: demo.step++ }
    FrameAnimation { running: demo.Window.visibility !== Window.Minimized; onTriggered: demo.clock += frameTime }

    Repeater {
        model: 3
        Rectangle {
            required property int index
            readonly property real part: Math.max(0, Math.min(1, demo.burstAt * 1.3 - index * 0.14))
            width: Math.hypot(demo.width, demo.height) * part; height: width; radius: width / 2
            x: (demo.width - width) / 2; y: core.y + core.height / 2 - height / 2
            visible: burst.running
            color: index === 0 ? Theme.fade(demo.accent, 0.10 * (1 - part)) : "transparent"
            border.width: 10 - index * 3
            border.color: Theme.fade(demo.accent, (1 - part) * (0.7 - index * 0.18))
        }
    }
    property real burstAt: 0
    NumberAnimation { id: burst; target: demo; property: "burstAt"; from: 0; to: 1; duration: 1300; easing.type: Easing.OutCubic }

    Core {
        id: core
        width: Math.min(demo.width * 0.72, demo.height * 0.62); height: width
        anchors.horizontalCenter: parent.horizontalCenter
        y: demo.height * 0.02
        shapeTo: demo.figures[demo.step % 8]
        accent: demo.accent
        accent2: Qt.hsla((demo.accent.hslHue + 0.92) % 1, demo.accent.hslSaturation, demo.accent.hslLightness, 1)
    }

    // an invented voice: the bars of a spectrum that is never silent
    Row {
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: 4
        Repeater {
            model: Math.floor(demo.width / 14)
            Rectangle {
                required property int index
                readonly property real wave: Math.abs(Math.sin(index * 0.21 + demo.clock * 2.3) * Math.sin(index * 0.067 - demo.clock * 1.1) + 0.35 * Math.sin(index * 0.9 + demo.clock * 5))
                anchors.bottom: parent.bottom
                width: 10; height: 6 + wave * demo.height * 0.10; radius: 3
                color: Theme.fade(demo.accent, 0.18 + wave * 0.35)
            }
        }
    }

    Column {
        width: parent.width; spacing: 6
        y: core.y + core.height - 8
        Cipher { id: name; width: parent.width; horizontalAlignment: Text.AlignHCenter; value: demo.now.title; head: true; size: 38 }
        Cipher { id: about; width: parent.width; horizontalAlignment: Text.AlignHCenter; value: demo.now.hint; size: 17; dim: true; delay: 180 }
        Item { width: 1; height: 16 }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 8
            Repeater {
                model: demo.modules
                Rectangle {
                    required property var modelData
                    required property int index
                    readonly property bool on: index === demo.step % demo.modules.length
                    width: 38; height: 38; radius: 10
                    scale: on ? 1.25 : 1
                    color: on ? Theme.fade(demo.accent, 0.28) : "#10121d"
                    border.color: on ? demo.accent : Theme.line
                    Behavior on scale { NumberAnimation { duration: 260; easing.type: Easing.OutBack } }
                    Icon { anchors.centerIn: parent; name: modelData.icon; size: 20; filled: parent.on; color: parent.on ? "#ffffff" : Theme.muted }
                }
            }
        }
    }

    Txt { x: 22; y: 18; text: "Ultimate Workspace Manager"; bold: true; size: 15 }
    Txt { anchors.right: parent.right; anchors.rightMargin: 22; y: 18; text: Theme.t("Демо. Esc или щелчок, чтобы выйти"); dim: true; size: 13 }
}
