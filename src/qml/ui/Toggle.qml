import QtQuick
import QtQuick.Controls.Basic

Switch {
    id: s
    property string hint
    spacing: 10
    padding: 0
    focusPolicy: Qt.TabFocus
    opacity: enabled ? 1 : 0.45
    HoverHandler { cursorShape: Qt.PointingHandCursor }
    indicator: Rectangle {
        y: Math.round((s.height - height) / 2)
        width: 38; height: 22; radius: 11
        color: s.checked ? Theme.fade(Theme.good, 0.24) : "#1a1d2e"
        border.width: s.visualFocus ? 2 : 1
        border.color: s.visualFocus ? Theme.accentText : s.checked ? Theme.fade(Theme.good, 0.75) : "#454c70"
        Behavior on color { ColorAnimation { duration: Theme.quick } }
        Rectangle {
            x: s.checked ? 19 : 3
            y: 3; width: 16; height: 16; radius: 8
            color: s.checked ? Theme.good : "#8790b5"
            Behavior on x { NumberAnimation { duration: Theme.quick; easing.type: Easing.OutCubic } }
            Behavior on color { ColorAnimation { duration: Theme.quick } }
        }
    }
    contentItem: Column {
        leftPadding: s.indicator.width + s.spacing
        Item { width: 1; height: s.hint === "" ? 1 : 0 }
        Txt { text: s.text; width: s.width - s.indicator.width - s.spacing; wrapMode: Text.Wrap; visible: s.text !== "" }
        Txt { text: s.hint; dim: true; size: 13; width: s.width - s.indicator.width - s.spacing; wrapMode: Text.Wrap; visible: s.hint !== "" }
    }
}
