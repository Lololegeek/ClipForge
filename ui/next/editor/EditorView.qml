import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtMultimedia
import "../../theme"
import "../controls"
import "cuts.js" as Cuts

// The open clip: video, settings on the right, timeline below. Holds the montage state shared by these parts;
// every change goes through the controller, which keeps undo and redo.
FocusScope {
    id: editor
    required property var library
    required property var actions
    required property var feed
    readonly property bool hasClip: !!appController.selected.path
    property var clip: ({})       // library row of the open clip, refreshed when it changes
    readonly property var player: stage.player
    readonly property bool playing: player.playbackState === MediaPlayer.PlayingState
    readonly property real duration: Math.max(0.1, Number(appController.selected.duration) || player.duration / 1000)
    readonly property var markers: clip.markers || []
    readonly property var kills: clip.kills || []
    readonly property var moments: markers.concat(kills).sort((a, b) => a - b)
    readonly property bool separateAudio: (appController.edit.audioTracks || 1) >= 3
    readonly property bool separateVoice: (appController.edit.audioTracks || 1) >= 4
    property alias now: transport.now

    // Montage
    property var pieces: []
    property int current: 0
    property bool foreign: false  // project whose segments overlap: shown as is, not editable here
    property bool dragging: false
    readonly property var piece: pieces[current] || ({ a: 0, b: 0, keep: true, speed: 1, zoom: 1, zoomX: 0.5, zoomY: 0.5, rank: 0 })
    readonly property var kept: Cuts.kept(pieces)
    readonly property real output: Cuts.length(pieces)

    // Sound and watermark, applied when exporting
    property real volume: 1
    property real gameVolume: 1
    property real micVolume: 1
    property real voiceVolume: 1
    property bool normalize: false
    property bool watermark: false
    property int corner: 3
    property string ratio: "source"

    // Texts: index of the selected one, -1 for none
    property int caption: -1

    // Slow motion: on the kill next to the head, else where the head is
    readonly property real focusAt: {
        const near = kills.filter(k => Math.abs(k - now) < 1.5).sort((a, b) => Math.abs(a - now) - Math.abs(b - now));
        return near.length ? near[0] : now;
    }
    readonly property bool focused: {
        appController.segments; // follows the montage
        return appController.killFocused(focusAt);
    }

    // Listening only
    property real listening: 1
    property bool muted: false

    function reload() {
        const id = appController.selected.id;
        const row = id ? clipLibrary.byId(id) : {};
        clip = row.id ? row : appController.selected;
    }
    function sync() {
        if (dragging)
            return;
        const next = Cuts.fromSegments(appController.segments, duration);
        foreign = next === null;
        const list = next || [];
        if (JSON.stringify(list) !== JSON.stringify(pieces)) {
            pieces = list;
            current = Math.max(0, Math.min(current, list.length - 1));
        }
        if (!appController.edit.cropped)
            ratio = ratio === "free" ? "free" : "source";
        else if (ratio === "source")
            ratio = "free";
    }
    // index: piece selected afterwards
    function commit(next, index) {
        if (!next)
            return;
        pieces = next;
        current = Math.max(0, Math.min(index, next.length - 1));
        appController.setSegments(Cuts.toSegments(next));
    }
    function opened() {
        reload();
        volume = gameVolume = micVolume = voiceVolume = 1;
        caption = -1;
        ratio = "source";
        current = 0;
        pieces = [];
        sync();
        current = Math.max(0, pieces.findIndex(p => p.keep));
        transport.reset();
    }
    property string openPath: ""
    function selectionMoved() {
        const path = appController.selected.path || "";
        if (path === openPath || stage.releasing)
            return reload();
        openPath = path;
        opened();
    }
    Component.onCompleted: selectionMoved()
    onDurationChanged: sync()
    Connections {
        target: appController
        function onSelectionChanged() {
            editor.selectionMoved();
        }
        function onEditChanged() {
            editor.sync();
        }
    }
    Connections {
        target: clipLibrary
        function onEdited() {
            editor.reload();
        }
    }

    // Takes the keyboard back from a text field: focusing the page alone would give it to the field again.
    function takeKeys() {
        keys.forceActiveFocus();
    }
    function split() {
        const next = Cuts.split(pieces, now);
        if (!next)
            return feed.toasts.show({ key: "cut", title: "Trop près d'une autre coupe" });
        commit(next, Cuts.indexAt(next, now));
    }
    function toggleKeep() {
        const at = piece.a + 0.01, next = Cuts.setKeep(pieces, current, !piece.keep);
        if (next)
            commit(next, Cuts.indexAt(next, at));
    }
    function toggleFocus() {
        const at = focusAt, on = focused;
        if (foreign || !appController.toggleKillFocus(at))
            return;
        current = Cuts.indexAt(pieces, at);
        if (!on)
            transport.seek(Math.max(0, at - 1.4)); // a run-up to watch it
    }
    function edge(side) {
        const i = Cuts.indexAt(pieces, now);
        if (!pieces[i] || !pieces[i].keep)
            return;
        const moved = Cuts.moveEdge(pieces, i, side, now);
        commit(moved.pieces, moved.index);
    }
    function toggleMarker() {
        if (!clip.id)
            return;
        const at = Math.round(now * 100) / 100, near = markers.findIndex(m => Math.abs(m - at) < 0.25);
        clipLibrary.setMarkers(clip.id, near >= 0 ? markers.filter((m, i) => i !== near) : markers.concat([at]));
    }
    function jumpMarker(step) {
        const list = step > 0 ? moments.filter(m => m > now + 0.15) : moments.filter(m => m < now - 0.15).reverse();
        if (list.length)
            transport.seek(list[0]);
    }
    function rename(name) {
        if (!clip.id || !name.trim() || name.trim() === clip.name)
            return;
        if (/[<>:"\/\\|?*]/.test(name))
            return feed.toasts.show({ error: true, title: "Un nom de fichier ne peut pas contenir < > : \" / \\ | ? *" });
        stage.release(() => {
            appController.renameSelected(name.trim());
            editor.openPath = appController.selected.path;
            editor.reload();
        });
    }
    function trash() {
        const id = clip.id, other = library.neighbour(id, 1) || library.neighbour(id, -1);
        if (!id)
            return;
        if (other)
            appController.openClipId(other.id);
        else
            window.page = 1;
        actions.trash([id]);
    }
    function back() {
        window.page = 1;
    }
    function shareRequested() {
        header.openShare();
    }
    function renameRequested() {
        header.editName();
    }

    Transport {
        id: transport
        player: stage.player
        audio: stage.audio
        pieces: editor.pieces
        duration: editor.duration
    }
    readonly property alias transport: transport

    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        visible: editor.hasClip
        EditorHeader {
            id: header
            visible: !window.immersive
            Layout.fillWidth: true
            view: editor
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.leftMargin: window.immersive ? 0 : 14
            Layout.rightMargin: window.immersive ? 0 : 14
            Layout.bottomMargin: window.immersive ? 0 : 12
            spacing: 14
            Stage {
                id: stage
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 160
                view: editor
            }
            Inspector {
                visible: !window.immersive
                Layout.preferredWidth: 296
                Layout.fillHeight: true
                view: editor
            }
        }
        Deck {
            visible: !window.immersive
            Layout.fillWidth: true
            view: editor
        }
    }
    ColumnLayout {
        visible: !editor.hasClip
        anchors.centerIn: parent
        spacing: 14
        Text {
            text: "Aucun clip ouvert"
            color: Theme.text
            font.family: Theme.font
            font.pixelSize: 22
            font.weight: Font.DemiBold
        }
        PushButton {
            Layout.alignment: Qt.AlignHCenter
            text: "Voir mes clips"
            onClicked: editor.back()
        }
    }
    EditorKeys {
        id: keys
        view: editor
        enabled: editor.hasClip
    }
}
