import QtQuick
import Uwm.Core

// What the automatic setup is doing right now: be quiet, speak, the result.
Rectangle {
    id: a
    readonly property string stage: App.audio.autoStage
    readonly property bool listening: stage === "silence" || stage === "voice"
    readonly property color tint: stage === "failed" ? Theme.warn : stage === "done" ? Theme.good : Theme.accent
    visible: stage !== "idle"
    height: visible ? Math.max(58, words.implicitHeight + 28) : 0
    radius: 10
    color: Theme.fade(tint, 0.12)
    border.color: Theme.fade(tint, 0.55)
    Column {
        id: words
        x: 16; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 80; spacing: 3
        Txt {
            width: parent.width; wrapMode: Text.Wrap; bold: true; size: 15
            text: a.stage === "silence" ? Theme.t("Помолчите несколько секунд: слушаю комнату")
                : a.stage === "voice" ? Theme.t("Теперь говорите обычным голосом: «раз, два, три, проверка микрофона»")
                : a.stage === "done" ? Theme.t("Готово") : Theme.t("Не получилось")
        }
        Txt { visible: !a.listening; width: parent.width; wrapMode: Text.Wrap; size: 13; dim: true; text: App.audio.autoNote }
    }
    IconBtn { anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter; ico: "x"; hint: Theme.t("Закрыть"); onClicked: App.audio.stopAuto() }
    Rectangle {
        visible: a.listening
        x: 1; anchors.bottom: parent.bottom; anchors.bottomMargin: 1; height: 3; radius: 1.5
        width: (a.width - 2) * App.audio.autoPart
        color: a.tint
    }
}
