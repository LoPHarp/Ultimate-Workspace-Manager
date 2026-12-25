import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Uwm.Core

Sheet {
    id: page
    moduleId: "combiner"
    readonly property var info: App.combiner.info
    readonly property var opts: App.combiner.options

    actions: [
        FolderBtn { text: App.combiner.root ? Theme.t("Другая папка") : Theme.t("Выбрать папку"); current: App.combiner.root; onChosen: p => App.combiner.root = p },
        Btn { text: Theme.t("Скопировать всё"); ico: "copy"; kind: "primary"; enabled: !!page.info.files; onClicked: App.combiner.copy() }
    ]

    DropArea { anchors.fill: parent; onDropped: d => { if (d.hasUrls) App.combiner.root = d.urls[0] } }

    Panel {
        id: left
        width: 350; height: parent.height
        title: App.combiner.root ? App.combiner.root.split("/").pop() : Theme.t("Файлы проекта"); ico: "tree-structure"
        actions: [
            Btn { small: true; kind: "ghost"; text: "git"; ico: "git-diff"; hint: Theme.t("Отметить файлы, изменённые после последнего коммита"); visible: !!App.combiner.root; onClicked: App.combiner.selectChanged() },
            Btn { small: true; kind: "ghost"; ico: "x"; hint: Theme.t("Снять все галочки"); visible: !!App.combiner.root; onClicked: App.combiner.selectNone() }
        ]
        Item {
            anchors.fill: parent
            Empty { visible: !App.combiner.root; ico: "folder-open"; title: Theme.t("Папка не выбрана"); hint: Theme.t("Перетащите сюда папку проекта или нажмите «Выбрать папку».") }
            Field { id: mask; visible: !!App.combiner.root; width: parent.width; ico: "funnel"; placeholderText: Theme.t("Отметить по маске: *.cpp *.h"); onAccepted: App.combiner.selectByMask(text) }
            TreeView {
                id: tree
                visible: !!App.combiner.root
                y: 44; width: parent.width; height: parent.height - y
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                model: App.combiner.root ? App.combiner.tree : null
                rootIndex: App.combiner.rootIndex
                ScrollBar.vertical: Bar {}
                columnWidthProvider: () => tree.width - 12
                rowHeightProvider: row => model && model.data(tree.index(row, 0)) === ".git" ? 0 : 29
                selectionModel: ItemSelectionModel {}
                delegate: Item {
                    id: node
                    required property TreeView treeView
                    required property bool isTreeNode
                    required property bool expanded
                    required property bool hasChildren
                    required property int depth
                    required property int row
                    required property int column
                    required property string fileName
                    required property int check
                    required property string sizeText
                    implicitHeight: 29
                    clip: true
                    implicitWidth: tree.width - 12
                    Rectangle { anchors.fill: parent; radius: 6; color: hov.hovered ? Theme.fade(Theme.text, 0.05) : "transparent" }
                    HoverHandler { id: hov; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: node.hasChildren ? tree.toggleExpanded(node.row) : App.combiner.toggle(tree.index(node.row, 0)) }
                    Icon { x: 4 + node.depth * 16; visible: node.hasChildren; name: node.expanded ? "caret-down" : "caret-right"; size: 12; color: Theme.muted; anchors.verticalCenter: parent.verticalCenter }
                    Rectangle {
                        id: box
                        x: 20 + node.depth * 16; width: 17; height: 17; radius: 5; anchors.verticalCenter: parent.verticalCenter
                        color: node.check ? Theme.accent : "#0c0e18"
                        border.color: node.check ? Theme.accentText : "#4b5378"
                        Icon { anchors.centerIn: parent; visible: node.check > 0; name: node.check === 2 ? "check" : "minus"; size: 13; color: "#ffffff" }
                        MouseArea { anchors.fill: parent; anchors.margins: -5; onClicked: App.combiner.toggle(tree.index(node.row, 0)) }
                    }
                    Icon { id: kind; x: box.x + 25; name: node.hasChildren ? (node.expanded ? "folder-open" : "folder") : "file-code"; size: 16; filled: node.hasChildren; color: node.hasChildren ? Theme.accentText : Theme.muted; anchors.verticalCenter: parent.verticalCenter }
                    Txt { x: kind.x + 23; text: node.fileName; size: 13; width: node.width - x - sz.width - 12; elide: Text.ElideRight; anchors.verticalCenter: parent.verticalCenter; color: node.check ? "#ffffff" : "#cdd3ee" }
                    Txt { id: sz; text: node.sizeText; size: 12; dim: true; anchors.right: parent.right; anchors.rightMargin: 6; anchors.verticalCenter: parent.verticalCenter }
                }
            }
        }
    }

    Panel {
        x: left.width + 16; width: parent.width - x; height: parent.height
        Item {
            anchors.fill: parent
            Flow {
                id: optsRow
                width: parent.width; spacing: 18
                Toggle { text: Theme.t("Дерево файлов сверху"); checked: page.opts.tree; onToggled: App.combiner.setOption("tree", checked) }
                Toggle { text: Theme.t("Блоки Markdown"); checked: page.opts.fences; onToggled: App.combiner.setOption("fences", checked) }
                Toggle { text: Theme.t("Номера строк"); checked: page.opts.lineNumbers; onToggled: App.combiner.setOption("lineNumbers", checked) }
                Toggle { text: Theme.t("Без пустых строк"); checked: page.opts.dropBlank; onToggled: App.combiner.setOption("dropBlank", checked) }
            }
            Rectangle {
                id: alarm
                visible: (page.info.secrets || []).length > 0
                y: optsRow.height + 12; width: parent.width; height: visible ? warn.height + 18 : 0; radius: 8
                color: Theme.fade(Theme.bad, 0.12); border.color: Theme.fade(Theme.bad, 0.6)
                Note { id: warn; x: 12; y: 9; width: parent.width - 24; ico: "warning-octagon"; tint: Theme.bad
                    text: Theme.t("Внутри похоже на ключи или пароли, проверьте перед отправкой: ") + (page.info.secrets || []).slice(0, 4).map(s => s.path + ":" + s.line + " (" + s.what + ")").join(", ") }
            }
            CodeArea {
                y: alarm.y + (alarm.visible ? alarm.height + 12 : 0); width: parent.width; height: parent.height - y - foot.height - 10
                readOnly: true
                text: App.combiner.output.length > 400000 ? App.combiner.output.slice(0, 400000) + "\n…" : App.combiner.output
                placeholder: Theme.t("Отметьте файлы слева, здесь появится общий текст.")
            }
            RowLayout {
                id: foot
                anchors.bottom: parent.bottom; width: parent.width; spacing: 16
                Txt { text: Theme.n(page.info.files || 0, "%1 файл", "%1 файла", "%1 файлов"); bold: true }
                Txt { text: Theme.n(page.info.lines || 0, "%1 строка", "%1 строки", "%1 строк"); dim: true }
                Txt { text: Theme.t("около %1 токенов", page.info.tokens || 0); dim: true }
                Txt { visible: (page.info.skipped || []).length > 0; text: Theme.t("пропущено: %1", (page.info.skipped || []).length); color: Theme.warn
                    HoverHandler { id: sk } Tip { shown: sk.hovered; text: (page.info.skipped || []).slice(0, 12).map(s => s.path + ": " + s.why).join("\n") } }
                Item { Layout.fillWidth: true }
                FolderBtn { small: true; folder: false; filters: ["Python (*.py)"]; ico: "file-py"; text: App.combiner.script ? App.combiner.script.split("/").pop() : Theme.t("Свой скрипт Python"); hint: Theme.t("Скрипт получит папку аргументом, список файлов на вход и вернёт готовый текст"); onChosen: p => App.combiner.script = p }
                IconBtn { visible: !!App.combiner.script; ico: "x"; hint: Theme.t("Вернуть встроенный сборщик"); onClicked: App.combiner.script = "" }
                FolderBtn { small: true; folder: false; save: true; fileName: "code.md"; text: Theme.t("В файл"); enabled: !!page.info.files; onChosen: p => App.combiner.saveAs(p) }
            }
        }
    }
}
