import QtQuick
import Uwm.Core

// One answer of the code helper.
Rectangle {
    id: card
    property var info: ({})
    height: col.height + 28
    radius: 11
    color: Qt.rgba(0.075, 0.085, 0.137, 0.95)
    border.color: Theme.line
    Column {
        id: col
        x: 15; y: 13; width: parent.width - 30; spacing: 9
        Item {
            width: parent.width; height: 26
            Icon { id: ic; name: card.info.icon || "info"; size: 20; color: Theme.accentText; anchors.verticalCenter: parent.verticalCenter }
            Txt { x: 30; text: card.info.title || ""; bold: true; size: 15; width: parent.width - 100; elide: Text.ElideRight; anchors.verticalCenter: parent.verticalCenter }
            Row {
                anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                Rectangle { visible: card.info.kind === "color"; width: 46; height: 22; radius: 6; color: card.info.kind === "color" ? (card.info.color || card.info.title || "transparent") : "transparent"; border.color: "#66ffffff" }
                IconBtn { size: 28; visible: !!card.info.link; ico: "arrow-square-out"; hint: card.info.link || ""; onClicked: App.openPath(card.info.link) }
                IconBtn { size: 28; ico: "copy"; hint: Theme.t("Скопировать"); onClicked: App.copy([card.info.title, card.info.body, card.info.code].filter(x => !!x).concat((card.info.rows || []).map(r => r.k + ": " + r.v)).join("\n")) }
            }
        }
        Txt { visible: !!card.info.body; text: card.info.body || ""; width: parent.width; wrapMode: Text.Wrap; lineHeight: 1.18; color: "#d5daf3" }
        Repeater {
            model: card.info.rows || []
            Row {
                required property var modelData
                width: col.width; spacing: 12
                Txt { text: modelData.k; dim: true; size: 13; width: Math.min(150, col.width * 0.34); elide: Text.ElideRight; mono: !/^[\p{L} ]+$/u.test(modelData.k) }
                Txt { text: modelData.v; size: 13; mono: /[<>(){}=:\/#]|^[\d.x-]+$/.test(modelData.v) && !/[а-яі]/i.test(modelData.v); width: col.width - Math.min(150, col.width * 0.34) - 12; wrapMode: Text.WrapAnywhere }
            }
        }
        Rectangle {
            visible: !!card.info.code
            width: parent.width; height: code.height + 20; radius: 7; color: "#0b0d17"; border.color: Theme.line
            TextEdit { id: code; x: 11; y: 10; width: parent.width - 22; readOnly: true; selectByMouse: true; text: card.info.code || ""; color: Theme.text; font.family: Theme.mono; font.pixelSize: 13; wrapMode: TextEdit.Wrap; textFormat: TextEdit.PlainText; selectionColor: Theme.accent }
            CodeColors { document: code.textDocument }
        }
    }
}
