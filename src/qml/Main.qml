import QtQuick
import QtQuick.Controls.Basic
import Uwm.Core

Window {
    id: win
    property bool startHidden: false
    property string page: "home"
    property var opened: ({ home: true })

    width: App.option("width", 1440)
    height: App.option("height", 900)
    minimumWidth: 1100
    minimumHeight: 680
    title: "Ultimate Workspace Manager"
    color: Theme.bg
    flags: Qt.Window | Qt.FramelessWindowHint
    visible: !startHidden

    onWidthChanged: saveSize.restart()
    onHeightChanged: saveSize.restart()
    onClosing: close => { if (App.toTray) { close.accepted = false; win.hide() } else App.quit() }

    function go(id) {
        stage.contentY = 0
        if (!opened[id]) {
            const o = Object.assign({}, opened)
            o[id] = true
            opened = o
        }
        page = id
    }
    function reveal() {
        win.show()
        if (win.visibility === Window.Minimized)
            win.showNormal()
        App.activate(win)
    }

    Timer { id: saveSize; interval: 600; onTriggered: if (win.visibility === Window.Windowed) { App.setOption("width", win.width); App.setOption("height", win.height) } }

    Connections {
        target: App
        function onOpenPage(p) { win.go(p) }
        function onShowWindow() { win.reveal() }
        function onToggleWindow() { win.visible && win.active ? win.hide() : win.reveal() }
        function onToast(text, level) { toasts.add(text, level) }
    }

    ShaderEffect {
        anchors.fill: parent
        property color accent: Theme.accent
        property color base: Theme.bg
        property size size: Qt.size(width, height)
        property point lamp: win.page === "home" ? Qt.point(0.5 + side.width / win.width / 2, 0.44) : Qt.point(0.86, -0.04)
        property real power: win.page === "home" ? 1.0 : 0.85
        property real time: 0
        property color second: Theme.accent2
        // twenty steps a second are enough for light this slow, and none while nobody looks
        Timer { interval: 50; repeat: true; running: Theme.motion && win.visible && win.visibility !== Window.Minimized && win.active; onTriggered: parent.time += 0.05 }
        Behavior on lamp { PropertyAnimation { duration: Theme.motion ? 700 : 0; easing.type: Easing.InOutCubic } }
        fragmentShader: "qrc:/shaders/room.frag.qsb"
    }

    TitleBar { id: bar; width: parent.width; win: win; onSearch: finder.open() }
    Sidebar { id: side; y: bar.height; height: parent.height - bar.height; narrow: win.width < 1340; page: win.page; onGo: id => win.go(id) }

    // Pages are laid out for a window of 900 points; in a lower one they scroll as a whole.
    Flickable {
        id: stage
        x: side.width; y: bar.height
        width: parent.width - x; height: parent.height - y
        contentWidth: width
        contentHeight: win.page === "home" ? height : Math.max(height, 800)
        interactive: contentHeight > height
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        ScrollBar.vertical: Bar {}

        component Slot: Loader {
            property string pageId
            anchors.fill: parent
            active: !!win.opened[pageId]
            visible: opacity > 0
            enabled: win.page === pageId
            opacity: win.page === pageId ? 1 : 0
            Behavior on opacity { NumberAnimation { duration: Theme.quick } }
        }
        Slot { pageId: "home"; sourceComponent: Home { onGo: id => win.go(id) } }
        Slot { pageId: "profiles"; sourceComponent: ProfilesPage {} }
        Slot { pageId: "audio"; sourceComponent: AudioPage { shown: win.page === "audio" && win.visible } }
        Slot { pageId: "discord"; sourceComponent: DiscordPage {} }
        Slot { pageId: "scratch"; sourceComponent: ScratchPage {} }
        Slot { pageId: "combiner"; sourceComponent: CombinerPage {} }
        Slot { pageId: "clipboard"; sourceComponent: ClipboardPage {} }
        Slot { pageId: "hud"; sourceComponent: HudPage {} }
        Slot { pageId: "calc"; sourceComponent: CalcPage {} }
        Slot { pageId: "git"; sourceComponent: GitPage {} }
        Slot { pageId: "downloads"; sourceComponent: DownloadsPage {} }
        Slot { pageId: "pocket"; sourceComponent: PocketPage {} }
        Slot { pageId: "sort"; sourceComponent: SortPage {} }
        Slot { pageId: "ocr"; sourceComponent: OcrPage {} }
        Slot { pageId: "updates"; sourceComponent: UpdatesPage {} }
        Slot { pageId: "neural"; sourceComponent: NeuralPage { shown: win.page === "neural" && win.visible } }
        Slot { pageId: "diag"; sourceComponent: DiagPage { shown: win.page === "diag" && win.visible } }
        Slot { pageId: "settings"; sourceComponent: SettingsPage {} }
    }

    // a new profile runs through the whole window as a wave of its colour
    Item {
        id: surge
        anchors.fill: parent
        clip: true
        visible: run.running
        property real at: 0
        readonly property real reach: Math.hypot(width, height) * 1.25
        property color tint: Theme.accent
        Repeater {
            model: 3
            Rectangle {
                required property int index
                readonly property real part: Math.max(0, Math.min(1, surge.at * 1.3 - index * 0.14))
                width: surge.reach * part; height: width; radius: width / 2
                x: side.width + (surge.width - side.width - width) / 2
                y: surge.height * 0.42 - height / 2
                color: index === 0 ? Theme.fade(surge.tint, 0.10 * (1 - part)) : "transparent"
                border.width: 10 - index * 3
                border.color: Theme.fade(surge.tint, (1 - part) * (0.85 - index * 0.22))
                antialiasing: true
            }
        }
        NumberAnimation { id: run; target: surge; property: "at"; from: 0; to: 1; duration: 1100; easing.type: Easing.OutCubic }
        Connections {
            target: App.profiles
            function onSwitched(p) { if (Theme.motion && win.visible) { surge.tint = p.color || Theme.accent; run.restart() } }
        }
    }

    property bool demo: false
    Loader {
        anchors.fill: parent
        active: win.demo
        sourceComponent: Demo { onClosed: win.demo = false }
    }

    Rectangle { anchors.fill: parent; color: "transparent"; border.color: Theme.fade(Theme.accent, win.active ? 0.55 : 0.25); visible: win.visibility !== Window.Maximized }

    Toasts { id: toasts; x: stage.x; width: stage.width; anchors.bottom: parent.bottom }
    Finder { id: finder; onGo: id => win.go(id) }

    Shortcut { sequences: ["Ctrl+K"]; onActivated: finder.open() }
    Shortcut { sequences: ["Alt+Home"]; onActivated: win.go("home") }
    Shortcut { sequences: ["Ctrl+,"]; onActivated: win.go("settings") }
    Shortcut { sequences: ["Ctrl+Q"]; onActivated: App.quit() }

    // The window has no frame of its own, so it brings the edges to grab.
    Repeater {
        model: win.visibility === Window.Maximized ? [] : [Qt.LeftEdge, Qt.RightEdge, Qt.TopEdge, Qt.BottomEdge, Qt.LeftEdge | Qt.TopEdge, Qt.RightEdge | Qt.TopEdge, Qt.LeftEdge | Qt.BottomEdge, Qt.RightEdge | Qt.BottomEdge]
        MouseArea {
            required property int modelData
            readonly property bool l: modelData & Qt.LeftEdge
            readonly property bool r: modelData & Qt.RightEdge
            readonly property bool t: modelData & Qt.TopEdge
            readonly property bool b: modelData & Qt.BottomEdge
            readonly property bool corner: (l || r) && (t || b)
            readonly property int grip: corner ? 12 : 5
            x: r ? win.width - grip : l ? 0 : 12
            y: b ? win.height - grip : t ? 0 : 12
            width: l || r ? grip : win.width - 24
            height: t || b ? grip : win.height - 24
            cursorShape: corner ? ((l && t) || (r && b) ? Qt.SizeFDiagCursor : Qt.SizeBDiagCursor) : l || r ? Qt.SizeHorCursor : Qt.SizeVerCursor
            onPressed: win.startSystemResize(modelData)
        }
    }

    ScratchPad {}
    HudWindow {}
    Flash { mainActive: win.visible && win.active }
    PocketEdge {}
    ScreenCrop { alone: !win.visible }
    ProfileOsd { mainVisible: win.visible && win.active }
}
