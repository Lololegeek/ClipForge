import QtQuick
import QtQuick.Controls
import "../theme"
import "clips"
import "controls"
import "shell"
import "../shared"

// The new interface: a top bar and one page at a time. `window.page` stays the single source of navigation,
// so opening a clip from Windows or the tray works the same in both interfaces.
FocusScope {
    id: shell
    readonly property string view: window.page <= 2 ? "clips" : ["editor", "games", "settings", "stats", "crosshair"][window.page - 3]
    property string setting: "" // setting to point at when Paramètres opens
    focus: true
    function openClip(id) {
        appController.openClipId(id);
    }
    function search() {
        palette.visible ? palette.close() : palette.open();
    }
    function go(target) {
        if (target === "home")
            clipState.clearFilters();
        window.page = target === "games" ? 4 : target === "settings" ? 5 : target === "editor" ? 3 : target === "stats" ? 6 : target === "crosshair" ? 7 : 1;
    }
    LibraryState {
        id: clipState
    }
    AppToasts {
        id: feed
        toasts: toastHost
        library: clipState
        onOpened: id => shell.openClip(id)
    }
    // Dropping videos anywhere imports them.
    DropArea {
        id: drop
        anchors.fill: parent
        keys: ["text/uri-list"]
        onDropped: event => {
            if (event.hasUrls)
                appController.importFiles(event.urls.map(u => u.toString()));
        }
    }
    TopBar {
        id: bar
        visible: !window.immersive
        height: visible ? implicitHeight : 0
        anchors.left: parent.left
        anchors.right: parent.right
        view: shell.view
        onGo: target => shell.go(target)
        onSearchRequested: shell.search()
        onReplayRequested: from => replay.toggleFrom(from)
    }
    Item {
        id: pages
        anchors.top: bar.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        // Kept alive under the other pages: coming back from a clip finds the same place in the list.
        ClipsView {
            anchors.fill: parent
            visible: shell.view === "clips"
            enabled: visible && !triage.active
            focus: visible
            library: clipState
            actions: clipActions
            onOpened: id => shell.openClip(id)
            onSort: clips => triage.start(clips)
        }
        Loader {
            id: page
            anchors.fill: parent
            focus: shell.view !== "clips"
            Component.onCompleted: load()
            function load() {
                const at = shell.view;
                if (at === "clips")
                    source = "";
                else if (at === "editor")
                    setSource("editor/EditorView.qml", { library: clipState, actions: clipActions, feed: feed });
                else if (at === "games")
                    setSource("games/GamesView.qml", { library: clipState });
                else if (at === "stats")
                    setSource("../shared/StatsView.qml");
                else if (at === "crosshair")
                    setSource("../shared/crosshair/CrosshairView.qml");
                else
                    setSource("settings/SettingsView.qml", { wanted: shell.setting });
                shell.setting = "";
            }
        }
    }
    onViewChanged: page.load()
    Connections {
        target: shell.view === "stats" ? page.item : null
        ignoreUnknownSignals: true
        function onOpened(id) {
            shell.openClip(id);
        }
    }
    ClipActions {
        id: clipActions
        library: clipState
        toasts: toastHost
        onOpened: id => shell.openClip(id)
    }
    Triage {
        id: triage
        anchors.fill: parent
        z: 20
        library: clipState
        onTrashed: ids => clipActions.trash(ids)
    }
    Rectangle {
        visible: drop.containsDrag
        anchors.fill: parent
        z: 30
        color: "#e60c0c0e"
        Rectangle {
            anchors.fill: parent
            anchors.margins: 18
            radius: 14
            color: "transparent"
            border.width: 2
            border.color: Theme.accent
        }
        Text {
            anchors.centerIn: parent
            text: "Dépose tes vidéos ici"
            color: Theme.text
            font.family: Theme.font
            font.pixelSize: 26
            font.weight: Font.DemiBold
        }
    }
    ToastHost {
        id: toastHost
        anchors.fill: parent
        anchors.bottomMargin: triage.active ? 104 : 0 // above the buttons of the quick sort
        z: 40
    }
    ReplayPanel {
        id: replay
    }
    Palette {
        id: palette
        library: clipState
        onClipChosen: id => shell.openClip(id)
        onSortRequested: clips => triage.start(clips)
        onSettingRequested: key => {
            shell.setting = key;
            if (window.page === 5)
                page.load();
            window.page = 5;
        }
    }
    Shortcut {
        sequences: ["Ctrl+K", StandardKey.Find]
        enabled: !triage.active
        onActivated: shell.search()
    }
    // First steps right after « Essayer maintenant »: say where the way back is.
    function welcome() {
        toastHost.show({
            title: "Bienvenue dans la nouvelle interface",
            sub: "Tu peux revenir à l'ancienne à tout moment dans Paramètres.",
            life: 9000,
            actions: [{ name: "Revenir", run: () => window.useNewInterface(false) }]
        });
    }
}
