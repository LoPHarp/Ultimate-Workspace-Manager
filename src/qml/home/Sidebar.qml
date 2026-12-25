import QtQuick
import Uwm.Core

Item {
    id: side
    property string page
    // In a small window the names step aside, the button below still brings them back.
    property bool narrow: false
    property bool forced: false
    onNarrowChanged: forced = false
    readonly property bool open: narrow ? forced : App.sidebarOpen
    signal go(string id)
    width: open ? 238 : 62
    Behavior on width { NumberAnimation { duration: Theme.calm; easing.type: Easing.OutCubic } }

    Rectangle { anchors.fill: parent; color: Qt.rgba(0.045, 0.05, 0.085, 0.78) }
    Rectangle { width: 1; height: parent.height; anchors.right: parent.right; color: Theme.line }

    component Line: Item {
        id: line
        property string pageId
        property string label
        property string glyph
        property var module: null
        readonly property bool on: side.page === pageId
        width: side.width; height: 35
        activeFocusOnTab: true
        Keys.onReturnPressed: side.go(pageId)
        Keys.onSpacePressed: side.go(pageId)
        Rectangle {
            x: 8; width: parent.width - 16; height: 33; radius: 7
            color: line.on ? Theme.accentSoft : area.containsMouse ? Theme.fade(Theme.text, 0.055) : "transparent"
            border.width: line.activeFocus ? 2 : 0; border.color: Theme.accentText
        }
        Rectangle { visible: line.on; x: 0; y: 6; width: 3; height: 21; radius: 1.5; color: Theme.accent }
        Icon { x: 21; name: line.glyph; size: 19; filled: line.on; color: line.on ? Theme.accentText : area.containsMouse ? Theme.text : Theme.muted; anchors.verticalCenter: parent.verticalCenter; anchors.verticalCenterOffset: -1 }
        Txt { x: 51; visible: side.width > 120; text: line.label; size: 14; color: line.on ? "#ffffff" : "#cdd3ee"; width: parent.width - 84; elide: Text.ElideRight; anchors.verticalCenter: parent.verticalCenter; anchors.verticalCenterOffset: -1 }
        Lamp { visible: !!line.module; state_: line.module ? line.module.lamp : "off"; busy: line.module ? line.module.busy : false; size: 6; x: side.width > 120 ? parent.width - 32 : 38; y: side.width > 120 ? 10 : 2 }
        MouseArea { id: area; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: side.go(line.pageId) }
        Tip { text: line.label; shown: area.containsMouse && side.width < 120; x: 66; y: 2 }
    }

    Flickable {
        anchors.fill: parent; anchors.bottomMargin: 92
        contentHeight: list.height + 12
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        Column {
            id: list
            y: 10; width: side.width
            Line { pageId: "home"; label: Theme.t("Пульт"); glyph: "circuitry" }
            Repeater {
                model: App.modules
                Column {
                    required property var modelData
                    required property int index
                    width: side.width
                    Item {
                        visible: index % 4 === 0
                        width: 1; height: visible ? (side.width > 120 ? 29 : 13) : 0
                        Txt { x: 20; y: 9; visible: side.width > 120; text: modelData.group; dim: true; size: 12 }
                        Rectangle { visible: side.width <= 120; x: 18; y: 6; width: 26; height: 1; color: Theme.line }
                    }
                    Line { pageId: modelData.id; label: modelData.title; glyph: modelData.icon; module: modelData.module }
                }
            }
        }
    }
    Column {
        anchors.bottom: parent.bottom; anchors.bottomMargin: 8
        Rectangle { width: side.width; height: 1; color: Theme.line }
        Item { width: 1; height: 7 }
        Line { pageId: "settings"; label: Theme.t("Настройки"); glyph: "gear" }
        Item {
            width: side.width; height: 36
            IconBtn { x: 14; ico: "sidebar-simple"; hint: side.open ? Theme.t("Свернуть панель") : Theme.t("Развернуть панель"); onClicked: side.narrow ? side.forced = !side.forced : App.sidebarOpen = !App.sidebarOpen }
        }
    }
}
