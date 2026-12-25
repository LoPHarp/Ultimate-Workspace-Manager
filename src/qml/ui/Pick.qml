import QtQuick
import QtQuick.Controls.Basic

ComboBox {
    id: c
    implicitHeight: 36
    implicitWidth: 180
    font.family: Theme.sans
    font.pixelSize: 14
    focusPolicy: Qt.TabFocus
    opacity: enabled ? 1 : 0.45
    contentItem: Txt { leftPadding: 12; rightPadding: 30; text: c.displayText; elide: Text.ElideRight }
    indicator: Icon { name: "caret-down"; size: 14; color: Theme.muted; x: c.width - 26; y: (c.height - height) / 2 }
    background: Rectangle {
        radius: 7
        color: Theme.panelAlt
        border.width: c.visualFocus ? 2 : 1
        border.color: c.visualFocus ? Theme.accentText : c.hovered || c.popup.visible ? Theme.accentLine : Theme.line
    }
    delegate: ItemDelegate {
        id: d
        required property var modelData
        required property int index
        width: ListView.view.width
        height: 34
        highlighted: c.highlightedIndex === index
        contentItem: Txt {
            text: c.textRole ? d.modelData[c.textRole] : d.modelData
            elide: Text.ElideRight
            color: c.currentIndex === d.index ? Theme.accentText : Theme.text
        }
        background: Rectangle { color: d.highlighted ? Theme.accentSoft : "transparent"; radius: 5 }
    }
    popup: Popup {
        y: c.height + 4
        width: Math.max(c.width, 160)
        implicitHeight: Math.min(contentItem.implicitHeight + 10, 320)
        padding: 5
        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: c.popup.visible ? c.delegateModel : null
            currentIndex: c.highlightedIndex
            ScrollBar.vertical: Bar {}
        }
        background: Rectangle { color: "#161929"; border.color: "#3b4163"; radius: 8 }
    }
}
