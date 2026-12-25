import QtQuick
import QtQuick.Layouts
import Uwm.Core

Sheet {
    id: page
    moduleId: "scratch"
    actions: [
        HotkeyHint { action: "scratch"; text: Theme.t("Открыть поверх всего"); anchors.verticalCenter: parent.verticalCenter },
        Btn { text: Theme.t("Показать"); ico: "arrow-square-out"; kind: "primary"; onClicked: App.toggleScratch() }
    ]
    Panel {
        id: left
        width: 270; height: parent.height
        title: Theme.t("Заметки"); ico: "notebook"
        actions: IconBtn { ico: "plus"; hint: Theme.t("Новая заметка"); onClicked: App.scratch.create() }
        Rows {
            id: notes
            anchors.fill: parent; spacing: 3
            model: App.scratch.notes
            delegate: Rectangle {
                required property var modelData
                readonly property bool on: App.scratch.currentId === modelData.id
                width: notes.width; height: 52; radius: 8
                color: on ? Theme.accentSoft : hov.hovered ? Theme.fade(Theme.text, 0.05) : "transparent"
                HoverHandler { id: hov; cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: App.scratch.currentId = modelData.id }
                Column {
                    x: 12; width: parent.width - 48; anchors.verticalCenter: parent.verticalCenter
                    Txt { text: modelData.title; width: parent.width; elide: Text.ElideRight; bold: on }
                    Txt { text: App.ago(modelData.at); dim: true; size: 12 }
                }
                IconBtn { visible: hov.hovered; anchors.right: parent.right; anchors.rightMargin: 6; anchors.verticalCenter: parent.verticalCenter; size: 28; ico: "trash"; hint: Theme.t("Удалить заметку"); onClicked: App.scratch.remove(modelData.id) }
            }
        }
    }
    Panel {
        x: left.width + 16; width: parent.width - x; height: parent.height
        CodeArea {
            id: edit
            width: parent.width; height: parent.height - 56
            wrap: true; mono: false; mode: "note"; size: App.scratch.fontSize
            placeholder: Theme.t("Пишите. Сохраняется само.\n\n# заголовок\n- [ ] задача\n- [x] сделано\n#метка")
            text: App.scratch.text
            onEdited: App.scratch.text = text
            Connections { target: App.scratch; function onTextChanged() { if (edit.text !== App.scratch.text) edit.text = App.scratch.text } }
        }
        RowLayout {
            anchors.bottom: parent.bottom; width: parent.width; spacing: 12
            Txt { text: Theme.t("Прозрачность окна"); dim: true; size: 13 }
            Slide { Layout.preferredWidth: 150; from: 0.35; to: 1; value: App.scratch.glass; onMoved: App.scratch.glass = value }
            Txt { text: Theme.t("Размер букв"); dim: true; size: 13; Layout.leftMargin: 14 }
            Slide { Layout.preferredWidth: 130; from: 12; to: 24; stepSize: 1; value: App.scratch.fontSize; onMoved: App.scratch.fontSize = value }
            Item { Layout.fillWidth: true }
            Txt { text: Theme.n(App.scratch.text.length, "%1 знак", "%1 знака", "%1 знаков"); dim: true; size: 13 }
        }
    }
}
