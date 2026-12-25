import QtQuick
import Uwm.Core

Item {
    id: bar
    required property Window win
    signal search()
    height: 48

    Rectangle { anchors.fill: parent; color: Qt.rgba(0.04, 0.043, 0.075, 0.72) }
    Rectangle { width: parent.width; height: 1; anchors.bottom: parent.bottom; color: Theme.line }

    MouseArea {
        anchors.fill: parent
        onPressed: bar.win.startSystemMove()
        onDoubleClicked: bar.win.visibility === Window.Maximized ? bar.win.showNormal() : bar.win.showMaximized()
    }

    Row {
        x: 16; height: parent.height; spacing: 11
        Image { source: "qrc:/images/icon.png"; width: 27; height: 27; mipmap: true; anchors.verticalCenter: parent.verticalCenter }
        Nick { size: 17; anchors.verticalCenter: parent.verticalCenter }
        Txt { text: "Workspace Manager"; dim: true; size: 13; anchors.verticalCenter: parent.verticalCenter; anchors.verticalCenterOffset: 1 }
    }

    Rectangle {
        id: search
        width: Math.min(420, bar.width * 0.32); height: 32; radius: 8
        anchors.centerIn: parent
        color: hover.hovered ? "#171a2a" : "#0c0e18"
        border.color: hover.hovered ? Theme.accentLine : Theme.line
        Icon { x: 11; name: "magnifying-glass"; size: 16; color: Theme.muted; anchors.verticalCenter: parent.verticalCenter }
        Txt { x: 36; text: Theme.t("Найти модуль или действие"); dim: true; size: 13; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 120; elide: Text.ElideRight }
        Keycaps { keys: "Ctrl+K"; size: 11; anchors.right: parent.right; anchors.rightMargin: 7; anchors.verticalCenter: parent.verticalCenter }
        HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: bar.search() }
    }

    Row {
        anchors.right: parent.right; anchors.rightMargin: 8
        height: parent.height; spacing: 4
        Seg {
            small: true; anchors.verticalCenter: parent.verticalCenter
            options: [{ id: "ru", text: "RU" }, { id: "uk", text: "UA" }, { id: "en", text: "EN" }]
            value: App.lang
            onPicked: id => App.lang = id
        }
        Item { width: 8; height: 1 }
        IconBtn { ico: "minus"; hint: Theme.t("Свернуть"); anchors.verticalCenter: parent.verticalCenter; onClicked: bar.win.showMinimized() }
        IconBtn { ico: bar.win.visibility === Window.Maximized ? "corners-in" : "square"; hint: Theme.t("Развернуть"); anchors.verticalCenter: parent.verticalCenter; onClicked: bar.win.visibility === Window.Maximized ? bar.win.showNormal() : bar.win.showMaximized() }
        IconBtn { ico: "x"; hint: App.toTray ? Theme.t("Убрать в трей") : Theme.t("Закрыть"); anchors.verticalCenter: parent.verticalCenter; onClicked: bar.win.close() }
    }
}
