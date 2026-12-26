import QtQuick
import Uwm.Core

// Patch bay: sixteen modules wired to the core. Whatever a module does runs to the core as light.
Item {
    id: home
    signal go(string id)
    readonly property int sideWidth: Math.min(312, Math.max(256, width * 0.262))
    readonly property int gap: 7
    readonly property int groupGap: 30
    readonly property real rowHeight: Math.min(72, (height - 44 - groupGap * 2 - gap * 6) / 8)
    readonly property real firstY: (height - (rowHeight * 8 + groupGap * 2 + gap * 6)) / 2
    property int hovered: -1

    function rowY(i) { const k = i % 8; return firstY + groupGap * (k > 3 ? 2 : 1) + k * rowHeight + (k - (k > 3 ? 1 : 0)) * gap }

    // the wires end on a circle around the core
    readonly property var ends: {
        const list = [], cx = width / 2, cy = core.y + core.height / 2, r = core.width * 0.352
        App.modules.forEach((m, i) => {
            const left = i < 8, k = i % 8
            const a = (k - 3.5) / 3.5 * 1.02
            list.push({
                x1: left ? 22 + sideWidth - 1 : width - 22 - sideWidth + 1, y1: rowY(i) + rowHeight / 2,
                x2: cx + (left ? -1 : 1) * Math.cos(a) * r, y2: cy + Math.sin(a) * r, on: m.module.lamp !== "off"
            })
        })
        return list
    }

    Wires {
        id: wires
        anchors.fill: parent
        lines: home.ends
        color: Theme.accent
        hovered: home.hovered
        alive: Theme.motion && home.visible
        onArrived: level => core.hit(level)
    }
    Connections {
        target: Journal
        function onEvent(module, level, text) {
            const i = App.modules.findIndex(m => m.id === module)
            if (i >= 0 && home.visible) wires.pulse(i, level)
        }
    }
    Connections {
        target: App.profiles
        function onSwitched(p) {
            if (!home.visible) return
            wires.wave(); core.hit(0)
            for (let i = 0; i < rows.count; i++) rows.itemAt(i).cipher()
        }
    }

    Repeater {
        id: rows
        model: App.modules
        ModuleRow {
            required property int index
            info: modelData
            order: index % 8
            mirrored: index >= 8
            x: index < 8 ? 22 : home.width - 22 - width
            y: home.rowY(index)
            width: home.sideWidth
            height: home.rowHeight
            onHover: on => home.hovered = on ? index : home.hovered === index ? -1 : home.hovered
            onOpened: home.go(info.id)
        }
    }
    Repeater {
        model: 4
        Txt {
            required property int index
            readonly property int first: index * 4
            text: App.modules[first].group
            dim: true; size: 13
            x: first < 8 ? 24 : home.width - 22 - home.sideWidth + 2
            y: home.rowY(first) - 23
        }
    }

    Core {
        id: core
        width: Math.min(home.width - home.sideWidth * 2 - 90, home.height * 0.66, 620)
        height: width
        x: (home.width - width) / 2
        y: Math.max(4, home.height * 0.385 - height / 2)
    }

    Column {
        id: under
        width: home.width - home.sideWidth * 2 - 110
        x: (home.width - width) / 2
        y: core.y + core.height * 0.93
        spacing: 12
        Cipher {
            value: Theme.t(App.profiles.active.name || "")
            head: true; size: 38
            color: "#ffffff"
            anchors.horizontalCenter: parent.horizontalCenter
        }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 8
            Repeater {
                model: App.profiles.profiles
                Rectangle {
                    id: chip
                    required property var modelData
                    readonly property bool on: modelData.id === App.profiles.current
                    readonly property color tint: modelData.color
                    width: chipRow.implicitWidth + 26; height: 36; radius: 18
                    color: on ? Theme.fade(tint, 0.22) : area.containsMouse ? Theme.fade(tint, 0.12) : Qt.rgba(0.067, 0.075, 0.122, 0.85)
                    border.color: on ? tint : area.containsMouse ? Theme.fade(tint, 0.6) : Theme.line
                    border.width: activeFocus ? 2 : 1
                    activeFocusOnTab: true
                    Keys.onReturnPressed: App.profiles.switchTo(modelData.id)
                    Row {
                        id: chipRow
                        anchors.centerIn: parent; spacing: 7
                        Icon { name: chip.modelData.icon; size: 17; filled: chip.on; color: Qt.lighter(chip.tint, 1.2); anchors.verticalCenter: parent.verticalCenter }
                        Txt { text: Theme.t(chip.modelData.name); color: chip.on ? "#ffffff" : Theme.text; anchors.verticalCenter: parent.verticalCenter }
                    }
                    MouseArea { id: area; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; enabled: !App.profiles.switching; onClicked: App.profiles.switchTo(chip.modelData.id) }
                }
            }
        }
        Item { width: 1; height: 2 }
        // while a profile is being switched its steps are here, the journal otherwise
        Column {
            id: feed
            width: Math.min(parent.width, 460)
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 7
            readonly property bool steps: App.profiles.switching || hold.running
            readonly property int room: Math.max(1, Math.floor((home.height - under.y - feed.y - 14) / 27))
            Connections { target: App.profiles; function onStepsChanged() { if (App.profiles.switching) hold.restart() } }
            Timer { id: hold; interval: 3500 }
            Repeater {
                model: feed.steps ? App.profiles.steps.slice(-feed.room) : Journal.entries.slice(0, feed.room)
                Row {
                    required property var modelData
                    spacing: 9
                    width: feed.width
                    readonly property color tint: feed.steps ? (modelData.state === "ok" ? Theme.good : modelData.state === "bad" ? Theme.bad : modelData.state === "warn" ? Theme.warn : Theme.accentText) : Theme.level(modelData.level)
                    Icon { name: feed.steps ? modelData.icon : (App.modules.find(m => m.id === modelData.module) || { icon: "circuitry" }).icon; size: 16; color: parent.tint; anchors.verticalCenter: parent.verticalCenter }
                    Txt { text: modelData.text; size: 13; width: feed.width - 25 - when.width - 18; elide: Text.ElideRight; anchors.verticalCenter: parent.verticalCenter }
                    Txt { id: when; text: feed.steps ? "" : App.clock(modelData.at); size: 12; dim: true; anchors.verticalCenter: parent.verticalCenter }
                }
            }
        }
    }
}
