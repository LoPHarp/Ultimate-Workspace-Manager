import QtQuick

Item {
    id: t
    height: 0
    function add(text, level) {
        for (let i = 0; i < list.count; ++i)
            if (list.get(i).text === text) return
        list.append({ text, level, key: Date.now() })
        if (list.count > 3) list.remove(0)
    }
    ListModel { id: list }
    Column {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom; anchors.bottomMargin: 26
        spacing: 8
        move: Transition { NumberAnimation { property: "y"; duration: Theme.quick } }
        Repeater {
            model: list
            Rectangle {
                id: box
                required property string text
                required property int level
                required property int index
                width: Math.min(label.implicitWidth + 62, t.width - 60)
                height: label.height + 24; radius: 10
                anchors.horizontalCenter: parent.horizontalCenter
                color: "#1b1f31"
                border.color: Theme.fade(Theme.level(level), 0.7)
                Icon { x: 15; name: box.level === 1 ? "check-circle" : box.level === 2 ? "warning" : box.level === 3 ? "x-circle" : "info"; filled: true; size: 19; color: Theme.level(box.level); anchors.verticalCenter: parent.verticalCenter }
                Txt { id: label; x: 44; text: box.text; width: Math.min(implicitWidth, t.width - 122); wrapMode: Text.Wrap; anchors.verticalCenter: parent.verticalCenter }
                Timer { interval: 2600 + box.text.length * 38; running: true; onTriggered: list.remove(box.index) }
                TapHandler { onTapped: list.remove(box.index) }
                NumberAnimation on opacity { from: 0; to: 1; duration: Theme.calm }
            }
        }
    }
}
