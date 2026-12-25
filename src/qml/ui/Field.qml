import QtQuick
import QtQuick.Controls.Basic

TextField {
    id: f
    property string ico
    property bool mono: false
    property bool wrong: false

    implicitHeight: 36
    implicitWidth: 200
    leftPadding: ico !== "" ? 36 : 12
    rightPadding: 12
    color: Theme.text
    font.family: mono ? Theme.mono : Theme.sans
    font.pixelSize: 14
    placeholderTextColor: "#7f88ad"
    selectionColor: Theme.fade(Theme.accent, 0.55)
    selectedTextColor: "#ffffff"
    selectByMouse: true
    // A long value shows its beginning until it is being edited.
    onTextChanged: if (!activeFocus) cursorPosition = 0
    onActiveFocusChanged: if (!activeFocus) cursorPosition = 0
    opacity: enabled ? 1 : 0.5
    background: Rectangle {
        radius: 7
        color: "#0c0e18"
        border.width: f.activeFocus ? 1.5 : 1
        border.color: f.wrong ? Theme.bad : f.activeFocus ? Theme.accent : f.hovered ? "#3b4163" : Theme.line
        Icon { visible: f.ico !== ""; name: f.ico; size: 17; x: 11; anchors.verticalCenter: parent.verticalCenter; color: Theme.muted }
    }
}
