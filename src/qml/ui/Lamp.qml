import QtQuick

// Green: works. Amber: wants attention. Red: broken. Grey: switched off.
Item {
    property string state_: "off"
    property int size: 8
    property bool busy: false
    readonly property color tint: Theme.lamp(state_)

    implicitWidth: size + 8
    implicitHeight: size + 8

    Rectangle {
        anchors.fill: parent
        radius: width / 2
        color: Theme.fade(parent.tint, parent.state_ === "off" ? 0 : 0.24)
    }
    Rectangle {
        id: dot
        anchors.centerIn: parent
        width: parent.size; height: width; radius: width / 2
        color: parent.tint
        SequentialAnimation on opacity {
            running: busy && Theme.motion
            loops: Animation.Infinite
            NumberAnimation { to: 0.25; duration: 420 }
            NumberAnimation { to: 1; duration: 420 }
            onStopped: dot.opacity = 1
        }
    }
}
