import QtQuick

Row {
    property string keys
    property int size: 12
    spacing: 4
    Repeater {
        model: keys === "" ? [] : keys.split("+")
        Rectangle {
            required property string modelData
            width: Math.max(cap.implicitWidth + 12, height); height: size + 10; radius: 5
            color: "#1d2136"
            border.color: "#454c70"
            Txt { id: cap; anchors.centerIn: parent; text: modelData === "Space" ? "Space" : modelData; size: parent.parent.size; mono: true; color: "#cfd6f5" }
        }
    }
}
