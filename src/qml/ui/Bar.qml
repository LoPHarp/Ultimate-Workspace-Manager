import QtQuick
import QtQuick.Controls.Basic

ScrollBar {
    id: s
    implicitWidth: 10
    implicitHeight: 10
    padding: 2
    minimumSize: 0.06
    contentItem: Rectangle {
        implicitWidth: 6; implicitHeight: 6; radius: 3
        color: s.pressed ? Theme.accent : s.hovered ? "#5a628a" : "#3a4060"
        opacity: s.size < 1 && s.policy !== ScrollBar.AlwaysOff ? 1 : 0
    }
}
