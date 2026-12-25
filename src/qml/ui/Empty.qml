import QtQuick

// An empty place says what to do.
Column {
    id: e
    property string ico: "tray"
    property string title
    property string hint
    property alias actions: a.data
    spacing: 8
    width: Math.min(parent.width - 40, 380)
    anchors.centerIn: parent
    Icon { name: e.ico; size: 40; color: Theme.accentText; anchors.horizontalCenter: parent.horizontalCenter }
    Txt { text: e.title; bold: true; size: 16; width: parent.width; wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter }
    Txt { text: e.hint; dim: true; size: 13; width: parent.width; wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter; visible: text !== "" }
    Row { id: a; spacing: 8; anchors.horizontalCenter: parent.horizontalCenter; topPadding: 6 }
}
