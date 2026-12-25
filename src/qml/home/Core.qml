import QtQuick
import Uwm.Core

// The body in the middle of the home screen.
Item {
    id: core
    property real shape: App.profiles.active.shape || 0
    property real energy: 0
    property color flashColor: Theme.accent
    property real flashPower: 0
    property real kick: 1
    readonly property bool running: visible && Theme.motion && Window.window && Window.window.visible && Window.window.visibility !== Window.Minimized
    Behavior on shape { NumberAnimation { duration: Theme.motion ? 1300 : 0; easing.type: Easing.InOutCubic } }

    function hit(level) {
        flashColor = Theme.level(level)
        flash.restart()
        ring.restart()
    }
    NumberAnimation { id: ring; target: core; property: "kick"; from: 0; to: 1; duration: 900; easing.type: Easing.OutCubic }
    NumberAnimation { id: flash; target: core; property: "flashPower"; from: 1; to: 0; duration: 1100; easing.type: Easing.OutQuad }

    ShaderEffect {
        id: fx
        anchors.fill: parent
        property real time: 3.2
        property real shape: core.shape
        property real energy: core.energy
        property real kick: core.kick
        property color accent: Theme.accent
        property color accent2: Theme.accent2
        property vector4d flash: Qt.vector4d(core.flashColor.r, core.flashColor.g, core.flashColor.b, core.flashPower)
        property vector2d tilt: Qt.vector2d(0, 0)
        fragmentShader: "qrc:/shaders/core.frag.qsb"
    }
    function advance(dt) {
        fx.time += dt
        const level = Math.min(1, App.audio.peak * 0.9 + flashPower * 0.35)
        energy += (level - energy) * Math.min(1, dt * (level > energy ? 14 : 4))
        if (drag.active) return
        spin *= Math.exp(-dt * 2.2)
        fx.tilt = Qt.vector2d(fx.tilt.x + spin * dt, fx.tilt.y * Math.exp(-dt * 0.7))
    }
    property real spin: 0
    // Every frame while a person looks at it, a third of that when the window is in the background.
    FrameAnimation { running: core.running && core.Window.active; onTriggered: core.advance(Math.min(0.05, frameTime)) }
    Timer { running: core.running && !core.Window.active; interval: 50; repeat: true; onTriggered: core.advance(0.05) }

    DragHandler {
        id: drag
        target: null
        property vector2d from
        onActiveChanged: active ? from = fx.tilt : core.spin = -centroid.velocity.x * 0.006
        onTranslationChanged: if (active) fx.tilt = Qt.vector2d(from.x - translation.x * 0.009, Math.max(-1.2, Math.min(1.2, from.y + translation.y * 0.007)))
    }
    HoverHandler { cursorShape: drag.active ? Qt.ClosedHandCursor : Qt.OpenHandCursor }
}
