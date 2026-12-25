import QtQuick
import QtQuick.Controls.Basic

Slider {
    id: s
    property color tint: Theme.accent
    property real zero: from      // the bar grows from here
    implicitHeight: 24
    implicitWidth: 180
    padding: 0
    focusPolicy: Qt.TabFocus
    opacity: enabled ? 1 : 0.45
    background: Rectangle {
        y: Math.round((s.height - height) / 2)
        width: s.width; height: 4; radius: 2
        color: "#262b42"
        Rectangle {
            readonly property real origin: (s.zero - s.from) / (s.to - s.from) * parent.width
            readonly property real v: s.visualPosition * parent.width
            x: Math.min(origin, v); width: Math.abs(v - origin); height: parent.height; radius: 2
            color: s.tint
        }
    }
    handle: Rectangle {
        x: s.visualPosition * (s.width - width)
        y: Math.round((s.height - height) / 2)
        width: 16; height: 16; radius: 8
        color: s.pressed ? "#ffffff" : Theme.text
        border.width: 4
        border.color: s.tint
        Rectangle { anchors.centerIn: parent; width: 26; height: 26; radius: 13; z: -1; color: Theme.fade(s.tint, s.hovered || s.pressed || s.visualFocus ? 0.28 : 0) }
    }
}
