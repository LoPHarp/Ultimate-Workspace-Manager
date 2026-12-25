import QtQuick

// A line that explains or warns.
Row {
    id: n
    property string text
    property string ico: "info"
    property color tint: Theme.muted
    spacing: 9
    Icon { id: i; name: n.ico; size: 17; color: n.tint; y: 1 }
    Txt { text: n.text; width: n.width - i.width - n.spacing; wrapMode: Text.Wrap; size: 13; color: n.tint === Theme.muted ? Theme.muted : Theme.text; lineHeight: 1.15 }
}
