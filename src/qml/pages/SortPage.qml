import QtQuick
import QtQuick.Layouts
import Uwm.Core

Sheet {
    id: page
    moduleId: "sort"
    readonly property var cfg: App.sort.config
    property var marked: ({})
    readonly property int markedCount: Object.keys(marked).length
    Connections { target: App.sort; function onChanged() { if (!App.sort.lines.length) page.marked = ({}) } }

    actions: [
        Btn { text: Theme.t("Из буфера"); ico: "clipboard-text"; kind: "ghost"; onClicked: { if (App.clipboard.items.length) App.sort.setText(App.clipboard.fullText(App.clipboard.items[0].id)) } },
        FolderBtn { folder: false; text: Theme.t("Открыть файл"); onChosen: p => { page.marked = ({}); App.sort.open(p) } }
    ]
    DropCopy { anchors.fill: parent; onDropped: d => { if (d.hasUrls) App.sort.open(d.urls[0]) } }

    Panel {
        id: tools
        width: 330; height: parent.height
        title: Theme.t("Сортировка"); ico: "sort-ascending"
        Item {
            anchors.fill: parent
            Column {
                width: parent.width; spacing: 11
                Repeater {
                    model: [[3, Theme.t("По началу и алфавиту")], [0, Theme.t("Группы по началу строки")], [2, Theme.t("По алфавиту")], [1, Theme.t("По целой строке")]]
                    Rectangle {
                        required property var modelData
                        readonly property bool on: page.cfg.method === modelData[0]
                        width: parent.width; height: 34; radius: 8; color: on ? Theme.accentSoft : mh.hovered ? Theme.fade(Theme.text, 0.05) : "transparent"; border.color: on ? Theme.accentLine : Theme.line
                        HoverHandler { id: mh; cursorShape: Qt.PointingHandCursor }
                        TapHandler { onTapped: App.sort.setConfig("method", modelData[0]) }
                        Rectangle { x: 11; width: 14; height: 14; radius: 7; anchors.verticalCenter: parent.verticalCenter; color: "transparent"; border.color: on ? Theme.accentText : "#4b5378"; Rectangle { anchors.centerIn: parent; width: 6; height: 6; radius: 3; visible: on; color: Theme.accentText } }
                        Txt { x: 34; text: modelData[1]; height: parent.height }
                    }
                }
                Column {
                    width: parent.width; spacing: 3
                    enabled: page.cfg.method === 0 || page.cfg.method === 3; opacity: enabled ? 1 : 0.45
                    Txt { text: Theme.t("Сравнивать первые знаки: %1", page.cfg.prefix); dim: true; size: 13 }
                    Slide { width: parent.width; from: 1; to: 30; stepSize: 1; value: page.cfg.prefix; onMoved: App.sort.setConfig("prefix", value) }
                }
                Txt { text: Theme.t("Повторы: %1", App.sort.duplicates); dim: true; size: 13 }
                Seg { small: true; value: page.cfg.duplicates; options: [{ id: 0, text: Theme.t("оставить") }, { id: 1, text: Theme.t("убрать") }, { id: 2, text: Theme.t("в конец") }]; onPicked: id => App.sort.setConfig("duplicates", id) }
                Toggle { width: parent.width; text: Theme.t("Писать заголовки групп"); checked: page.cfg.headers; onToggled: App.sort.setConfig("headers", checked) }
                Row {
                    spacing: 8
                    Btn { kind: "primary"; ico: "sort-ascending"; text: Theme.t("Отсортировать"); enabled: App.sort.lines.length > 0; onClicked: App.sort.applySort() }
                    Btn { ico: "arrow-u-up-left"; text: Theme.t("Вернуть"); enabled: App.sort.modified; onClicked: App.sort.revert() }
                }
            }
            Column {
                anchors.bottom: parent.bottom; width: parent.width; spacing: 9
                Rectangle { width: parent.width; height: 1; color: Theme.line }
                Txt { text: Theme.t("Зашифровать в .csort"); bold: true }
                Field { id: pass; width: parent.width; echoMode: TextInput.Password; ico: "key"; placeholderText: Theme.t("Пароль для файла") }
                Row {
                    spacing: 8
                    FolderBtn { folder: false; save: true; suffix: "csort"; fileName: "list.csort"; ico: "lock"; text: Theme.t("Зашифровать"); enabled: pass.text !== "" && App.sort.lines.length > 0 && !App.sort.busy; onChosen: p => { App.sort.encryptTo(p, pass.text, false); pass.text = "" } }
                    FolderBtn { folder: false; save: true; suffix: "txt"; fileName: "list.txt"; text: Theme.t("Как текст"); enabled: App.sort.lines.length > 0; onChosen: p => App.sort.save(p) }
                }
                Txt { width: parent.width; wrapMode: Text.Wrap; dim: true; size: 13; text: Theme.t("Формат CipherSort 3: Argon2id и XChaCha20-Poly1305. Старые файлы CipherSort 1 и 2 открываются тоже.") }
            }
        }
    }

    Panel {
        x: tools.width + 16; width: parent.width - x; height: parent.height
        title: App.sort.file ? App.sort.file.split("/").pop() : Theme.t("Список"); ico: "list-dashes"
        actions: [
            Txt { visible: App.sort.lines.length > 0; text: Theme.n(App.sort.lines.length, "%1 строка", "%1 строки", "%1 строк") + (App.sort.format ? ", " + App.sort.format : ""); dim: true; size: 13; anchors.verticalCenter: parent.verticalCenter },
            Btn { small: true; ico: "arrow-square-out"; text: Theme.t("Открыть ссылки: %1", page.markedCount); visible: page.markedCount > 0; onClicked: App.sort.openLinks(Object.keys(page.marked)) }
        ]
        Item {
            anchors.fill: parent
            Empty {
                visible: !App.sort.lines.length && !App.sort.needsPassword
                ico: "sort-ascending"; title: Theme.t("Откройте список"); hint: Theme.t("Подойдёт любой текст, по записи в строке: ссылки, ключи, адреса. Файл можно просто перетащить сюда.")
            }
            Column {
                visible: App.sort.needsPassword
                anchors.centerIn: parent; width: 330; spacing: 12
                Icon { name: "lock-key"; size: 42; color: Theme.accentText; anchors.horizontalCenter: parent.horizontalCenter }
                Txt { text: Theme.t("Файл зашифрован"); bold: true; size: 17; anchors.horizontalCenter: parent.horizontalCenter }
                Field { id: open; width: parent.width; echoMode: TextInput.Password; placeholderText: Theme.t("Пароль"); enabled: !App.sort.busy; onAccepted: { App.sort.unlock(text); text = "" } }
                Btn { width: parent.width; kind: "primary"; text: App.sort.busy ? Theme.t("Проверяю…") : Theme.t("Открыть"); ico: "lock-open"; enabled: open.text !== "" && !App.sort.busy; onClicked: { App.sort.unlock(open.text); open.text = "" } }
            }
            Rows {
                id: lines
                anchors.fill: parent
                visible: App.sort.lines.length > 0
                model: App.sort.lines
                delegate: Rectangle {
                    id: line
                    required property string modelData
                    required property int index
                    readonly property bool link: /https?:\/\//.test(modelData)
                    width: lines.width; height: 30; radius: 5
                    color: page.marked[index] ? Theme.accentSoft : lh.hovered ? Theme.fade(Theme.text, 0.045) : "transparent"
                    HoverHandler { id: lh }
                    TapHandler { onTapped: { const m = Object.assign({}, page.marked); if (m[line.index]) delete m[line.index]; else m[line.index] = true; page.marked = m } }
                    Txt { width: 44; text: line.index + 1; mono: true; size: 12; dim: true; horizontalAlignment: Text.AlignRight; height: parent.height }
                    Txt { x: 58; width: parent.width - 130; text: line.modelData; mono: true; size: 13; elide: Text.ElideRight; height: parent.height; color: line.link ? "#7cc7ff" : Theme.text }
                    Row {
                        visible: lh.hovered; anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter
                        IconBtn { size: 26; ico: "copy"; hint: Theme.t("Скопировать"); onClicked: App.copy(line.modelData) }
                        IconBtn { size: 26; ico: "x"; hint: Theme.t("Удалить строку"); onClicked: App.sort.removeLine(line.index) }
                    }
                }
            }
        }
    }
}
