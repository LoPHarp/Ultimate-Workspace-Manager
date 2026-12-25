import QtQuick
import QtQuick.Layouts
import Uwm.Core

Sheet {
    id: page
    moduleId: "hud"
    actions: HotkeyHint { action: "hud"; text: Theme.t("Выделите код в любой программе и нажмите"); anchors.verticalCenter: parent.verticalCenter }

    Panel {
        id: left
        width: Math.round(parent.width * 0.40); height: parent.height
        title: Theme.t("Попробовать здесь"); ico: "cursor-text"
        Item {
            anchors.fill: parent
            CodeArea {
                id: input
                width: parent.width; height: 170
                placeholder: "std::lower_bound"
                text: App.hud.source
                onEdited: wait.restart()
                Timer { id: wait; interval: 250; onTriggered: App.hud.inspect(input.text) }
            }
            Txt { id: cap; y: 186; text: Theme.t("Понимает:"); dim: true; size: 13 }
            Flow {
                y: 212; width: parent.width; spacing: 7
                Repeater {
                    model: ["std::lower_bound", "asyncio.gather", "SIGSEGV", "1766534400", "0xDEADBEEF", "^\\d{3}-\\d{2}$", "0 9 * * 1-5", "#ff4d8f", "eyJhbGciOiJIUzI1NiJ9.eyJzdWIiOiJkZW1vIiwiZXhwIjoxNzY3MjI1NjAwfQ.c2ln", "chmod 754", "HTTP 429", "SGVsbG8sIHdvcmxkIQ=="]
                    Btn { required property string modelData; small: true; mono: true; text: modelData.length > 22 ? modelData.slice(0, 20) + "…" : modelData; onClicked: { input.text = modelData; App.hud.inspect(modelData) } }
                }
            }
            Column {
                anchors.bottom: parent.bottom; width: parent.width; spacing: 11
                Note { width: parent.width; ico: "database"; text: Theme.t("Встроенный справочник: %1 статей, работает без интернета. Время, цвета, числа, токены и регулярные выражения разбираются на месте.", App.hud.referenceSize) }
                Toggle { width: parent.width; text: Theme.t("Искать ещё и в интернете"); hint: Theme.t("cppreference и перевод через скрипт Python"); checked: App.hud.online; onToggled: App.hud.online = checked }
                RowLayout {
                    width: parent.width
                    Txt { text: App.hud.script.split("/").pop() || Theme.t("Скрипт не найден"); mono: true; size: 13; Layout.fillWidth: true; elide: Text.ElideMiddle }
                    FolderBtn { small: true; folder: false; ico: "file-py"; filters: ["Python (*.py)"]; text: Theme.t("Свой скрипт"); hint: Theme.t("Получает текст на вход, возвращает карточки в JSON"); onChosen: p => App.hud.script = p }
                }
            }
        }
    }
    Scroller {
        x: left.width + 16; width: parent.width - x; height: parent.height
        Repeater { model: App.hud.cards; HudCard { required property var modelData; info: modelData; width: parent.width } }
    }
    Empty { x: left.width + 16 + (parent.width - left.width - 16 - width) / 2; anchors.centerIn: undefined; y: parent.height * 0.4; visible: !App.hud.cards.length; ico: "code"; title: Theme.t("Карточки появятся здесь"); hint: Theme.t("Выберите пример слева или вставьте свой кусок кода.") }
}
