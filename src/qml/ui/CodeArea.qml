import QtQuick
import QtQuick.Controls.Basic

// Scrollable text with colours, for code, diffs, logs and notes.
Rectangle {
    id: area
    property alias text: edit.text
    property alias readOnly: edit.readOnly
    property alias mode: colors.mode
    property alias placeholder: edit.placeholderText
    property alias editor: edit
    property bool wrap: false
    property bool mono: true
    property int size: 13
    property bool stickToEnd: false
    signal edited()

    radius: 8
    color: "#0b0d17"
    border.color: edit.activeFocus && !edit.readOnly ? Theme.accentLine : Theme.line

    ScrollView {
        id: scroll
        anchors.fill: parent
        anchors.margins: 1
        clip: true
        ScrollBar.vertical: Bar { x: scroll.width - width; height: scroll.height }
        ScrollBar.horizontal: Bar { y: scroll.height - height; width: scroll.width; policy: area.wrap ? ScrollBar.AlwaysOff : ScrollBar.AsNeeded }
        contentWidth: area.wrap ? availableWidth : -1
        TextArea {
            id: edit
            padding: 12
            color: Theme.text
            font.family: area.mono ? Theme.mono : Theme.sans
            font.pixelSize: area.size
            font.features: area.mode === "diff" || area.mode === "log" ? { "calt": 0 } : ({})  // "+++" must stay three signs
            placeholderTextColor: "#7f88ad"
            selectionColor: Theme.fade(Theme.accent, 0.5)
            selectedTextColor: "#ffffff"
            selectByMouse: true
            wrapMode: area.wrap ? TextEdit.Wrap : TextEdit.NoWrap
            textFormat: TextEdit.PlainText
            tabStopDistance: 28
            background: null
            onTextChanged: {
                if (activeFocus) area.edited()
                if (area.stickToEnd) Qt.callLater(() => { cursorPosition = length })
            }
        }
    }
    CodeColors { id: colors; document: edit.textDocument }
}
