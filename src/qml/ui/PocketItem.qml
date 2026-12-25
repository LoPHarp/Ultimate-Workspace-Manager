import QtQuick
import Uwm.Core

// A file of the pocket: can be dragged out into any program.
Rectangle {
    id: item
    required property var modelData
    radius: 10
    color: hov.hovered ? Theme.panelAlt : "#0e101a"
    border.color: hov.hovered ? Theme.accentLine : Theme.line
    HoverHandler { id: hov; cursorShape: Qt.OpenHandCursor }

    Drag.dragType: Drag.Automatic
    Drag.supportedActions: Qt.CopyAction
    DragHandler { id: drag; target: null; onActiveChanged: { if (active) item.Drag.mimeData = App.pocket.mime(item.modelData.name); item.Drag.active = active } }
    Connections { target: hov; function onHoveredChanged() { if (hov.hovered) item.grabToImage(r => { item.Drag.imageSource = r.url }) } }
    TapHandler { onDoubleTapped: App.pocket.open(item.modelData.name) }

    Item {
        width: parent.width; height: parent.height - 48
        Image {
            visible: item.modelData.image
            anchors.fill: parent; anchors.margins: 9; anchors.bottomMargin: 2
            source: item.modelData.image ? item.modelData.url : ""
            sourceSize: Qt.size(260, 200); asynchronous: true
            fillMode: Image.PreserveAspectCrop
        }
        Icon {
            visible: !item.modelData.image
            anchors.centerIn: parent; size: 44; color: Theme.accentText
            name: item.modelData.dir ? "folder" : ({ pdf: "file-pdf", zip: "file-zip", gz: "file-zip", "7z": "file-zip", rar: "file-zip", txt: "file-text", md: "file-text", mp3: "file-audio", wav: "file-audio", flac: "file-audio", mp4: "file-video", mkv: "file-video", cpp: "file-cpp", h: "file-code", py: "file-py", js: "file-js", csv: "file-csv", xlsx: "file-xls", docx: "file-doc" })[item.modelData.ext] || "file"
        }
    }
    Txt { x: 10; anchors.bottom: parent.bottom; anchors.bottomMargin: 23; width: parent.width - 20; text: item.modelData.name; size: 13; elide: Text.ElideMiddle }
    Txt { x: 10; anchors.bottom: parent.bottom; anchors.bottomMargin: 7; text: item.modelData.dir ? Theme.t("папка") : item.modelData.size; dim: true; size: 12 }
    IconBtn { visible: hov.hovered; anchors.right: parent.right; anchors.rightMargin: 4; y: 4; size: 27; ico: "x"; hint: Theme.t("Убрать"); onClicked: App.pocket.remove(item.modelData.name)
        background: Rectangle { radius: 7; color: "#cc0e101a" } }
}
