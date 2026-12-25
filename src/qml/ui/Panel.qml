import QtQuick

// A plate in the room: its upper edge catches the light of the lamp.
Rectangle {
    default property alias content: inside.data
    property int pad: 16
    property bool lit: true
    property string title
    property string ico
    property alias actions: tools.data
    readonly property int headHeight: title !== "" ? 46 : 0

    implicitWidth: 200
    implicitHeight: inside.childrenRect.height + pad + (headHeight || pad)
    radius: 11
    color: Qt.rgba(0.067, 0.075, 0.122, 0.90)
    border.color: Theme.line

    Rectangle {
        visible: parent.lit
        x: 12; width: parent.width - 24; height: 1
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: "transparent" }
            GradientStop { position: 0.35; color: Theme.fade(Theme.accent, 0.75) }
            GradientStop { position: 1; color: "transparent" }
        }
    }
    Item {
        visible: parent.title !== ""
        x: parent.pad; width: parent.width - parent.pad * 2; height: parent.headHeight
        Row {
            anchors.verticalCenter: parent.verticalCenter
            anchors.verticalCenterOffset: 2
            spacing: 8
            Icon { visible: ico !== ""; name: ico; size: 17; color: Theme.accentText; anchors.verticalCenter: parent.verticalCenter }
            Txt { text: title; bold: true; size: 15; anchors.verticalCenter: parent.verticalCenter }
        }
        Row { id: tools; anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; anchors.verticalCenterOffset: 2; spacing: 6 }
    }
    Item {
        id: inside
        x: parent.pad
        y: parent.headHeight > 0 ? parent.headHeight : parent.pad
        width: parent.width - parent.pad * 2
        height: parent.height - y - parent.pad
    }
}
