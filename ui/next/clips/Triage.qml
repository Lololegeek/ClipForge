import QtQuick
import QtQuick.Layouts
import QtMultimedia
import ClipForge.Playback 1.0
import "../../theme"
import "../controls"
import "../controls/format.js" as Format

// Quick sort of a session: each clip plays full screen, one key decides. Nothing is applied before the recap.
FocusScope {
    id: sorter
    required property var library
    property bool active: false
    property var clips: []
    property var choices: []   // "trash", "fav" or "keep", one per clip already seen
    property bool muted: false
    property string verdict: ""
    readonly property int index: choices.length
    readonly property var clip: clips[index] || null
    readonly property bool finished: active && clips.length > 0 && !clip
    readonly property var gone: clips.filter((c, i) => choices[i] === "trash")
    readonly property var kinds: ({
            trash: { name: "Jeter", icon: "trash", side: -1, ground: "#d13a161a", ink: Theme.danger },
            fav: { name: "Favori", icon: "star", side: 0, ground: "#d1232342", ink: "#b9b9ff" },
            keep: { name: "Garder", icon: "check", side: 1, ground: "#b80c0c0e", ink: Theme.text }
        })
    signal trashed(var ids)
    visible: active
    enabled: active

    function start(list) {
        const present = list.filter(c => !c.missing);
        if (!present.length)
            return;
        clips = present;
        choices = [];
        active = true;
        forceActiveFocus();
        load();
    }
    function load() {
        verdict = "";
        slide.opacity = 1;
        player.stop();
        player.source = clip ? window.fileUrl(appController.playable(clip.path)) : "";
        if (clip)
            player.play();
        else
            forceActiveFocus();
    }
    function decide(kind) {
        if (!clip || leave.running)
            return;
        verdict = kind;
        leave.start();
    }
    function undo() {
        if (!choices.length || leave.running)
            return;
        choices = choices.slice(0, -1);
        load();
    }
    function close() {
        active = false;
        player.stop();
        player.source = "";
        clips = [];
        choices = [];
    }
    function apply() {
        const by = kind => clips.filter((c, i) => choices[i] === kind).map(c => c.id);
        const trash = by("trash"), favorites = by("fav");
        clipLibrary.markSorted(clips.map(c => c.id));
        if (favorites.length)
            clipLibrary.favoriteMany(favorites, true);
        close();
        if (trash.length)
            trashed(trash);
    }
    function toggle() {
        player.playbackState === MediaPlayer.PlayingState ? player.pause() : player.play();
    }
    Keys.onPressed: event => {
        const run = {
            [Qt.Key_Left]: () => decide("trash"),
            [Qt.Key_Right]: () => decide("keep"),
            [Qt.Key_Up]: () => decide("fav"),
            [Qt.Key_Down]: undo,
            [Qt.Key_Space]: toggle,
            [Qt.Key_M]: () => muted = !muted,
            [Qt.Key_Escape]: close,
            [Qt.Key_Return]: () => { if (finished) apply(); }
        }[event.key];
        if (run && !event.isAutoRepeat)
            run();
        event.accepted = true;
    }
    Rectangle {
        anchors.fill: parent
        color: "#08080a"
        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            onWheel: wheel => wheel.accepted = true
        }
    }
    MediaPlayer {
        id: player
        loops: MediaPlayer.Infinite
        videoOutput: output
    }
    PlaybackAudio {
        mediaPlayer: player
        volume: sorter.muted ? 0 : 1
    }
    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 12
            Layout.leftMargin: 22
            spacing: 8
            Text {
                text: sorter.finished ? "Partie triée" : "Trier la partie"
                color: Theme.text
                font.family: Theme.font
                font.pixelSize: 16
                font.weight: Font.DemiBold
            }
            Text {
                Layout.fillWidth: true
                visible: !sorter.finished
                text: (sorter.index + 1) + " sur " + sorter.clips.length
                color: Theme.muted
                font.family: Theme.font
                font.pixelSize: 14
            }
            Item {
                visible: sorter.finished
                Layout.fillWidth: true
            }
            PushButton {
                quiet: true
                visible: !sorter.finished
                enabled: sorter.choices.length > 0
                iconName: "undo"
                text: "Revenir"
                shortcut: "↓"
                focusPolicy: Qt.NoFocus
                onClicked: sorter.undo()
            }
            PushButton {
                quiet: true
                visible: !sorter.finished
                iconName: sorter.muted ? "mute" : "sound"
                tip: "Couper le son (M)"
                focusPolicy: Qt.NoFocus
                onClicked: sorter.muted = !sorter.muted
            }
            PushButton {
                quiet: true
                iconName: "close"
                tip: "Fermer sans rien changer (Échap)"
                focusPolicy: Qt.NoFocus
                onClicked: sorter.close()
            }
        }
        Item {
            id: screen
            visible: !sorter.finished
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.leftMargin: 22
            Layout.rightMargin: 22
            Item {
                id: slide
                anchors.verticalCenter: parent.verticalCenter
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.horizontalCenterOffset: shift
                property real shift: 0
                width: Math.min(screen.width, screen.height * 16 / 9)
                height: width * 9 / 16
                rotation: shift / 90
                clip: rotation === 0
                Rectangle {
                    anchors.fill: parent
                    color: "#000000"
                }
                Image {
                    anchors.fill: parent
                    visible: player.position === 0
                    source: sorter.clip && sorter.clip.thumbnail ? window.fileUrl(sorter.clip.thumbnail) : ""
                    fillMode: Image.PreserveAspectFit
                    asynchronous: true
                }
                VideoOutput {
                    id: output
                    anchors.fill: parent
                    fillMode: VideoOutput.PreserveAspectFit
                }
                Rectangle {
                    readonly property string shown: drag.active ? (slide.shift < -90 ? "trash" : slide.shift > 90 ? "keep" : "") : sorter.verdict
                    readonly property var kind: sorter.kinds[shown] || null
                    anchors.fill: parent
                    visible: !!kind
                    color: kind ? kind.ground : "transparent"
                    Text {
                        anchors.centerIn: parent
                        text: parent.kind ? parent.kind.name : ""
                        color: parent.kind ? parent.kind.ink : "transparent"
                        font.family: Theme.font
                        font.pixelSize: 44
                        font.weight: Font.DemiBold
                    }
                }
                TapHandler {
                    onTapped: sorter.toggle()
                }
                DragHandler {
                    id: drag
                    target: null
                    yAxis.enabled: false
                    enabled: !leave.running
                    onTranslationChanged: if (active)
                        slide.shift = translation.x
                    onActiveChanged: {
                        if (active)
                            return;
                        if (Math.abs(slide.shift) > 90)
                            sorter.decide(slide.shift < 0 ? "trash" : "keep");
                        else
                            settle.start();
                    }
                }
                NumberAnimation {
                    id: settle
                    target: slide
                    property: "shift"
                    to: 0
                    duration: Theme.time(160)
                    easing.type: Easing.OutCubic
                }
            }
            SequentialAnimation {
                id: leave
                PauseAnimation {
                    duration: Theme.time(110)
                }
                ParallelAnimation {
                    NumberAnimation { target: slide; property: "shift"; to: sorter.verdict ? sorter.kinds[sorter.verdict].side * slide.width * 0.5 : 0; duration: Theme.time(190); easing.type: Easing.InCubic }
                    NumberAnimation { target: slide; property: "opacity"; to: 0; duration: Theme.time(190) }
                }
                onFinished: {
                    sorter.choices = sorter.choices.concat([sorter.verdict]);
                    slide.shift = 0;
                    sorter.load();
                }
            }
        }
        RowLayout {
            visible: !sorter.finished
            Layout.fillWidth: true
            Layout.margins: 22
            Layout.topMargin: 16
            Layout.bottomMargin: 14
            spacing: 8
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    Layout.fillWidth: true
                    text: sorter.clip ? sorter.clip.name : ""
                    color: Theme.text
                    elide: Text.ElideRight
                    font.family: Theme.font
                    font.pixelSize: 18
                    font.weight: Font.DemiBold
                }
                Text {
                    Layout.fillWidth: true
                    text: sorter.clip ? [Format.gameName(sorter.clip.game), Format.hour(sorter.clip.created), Theme.duration(sorter.clip.duration), Theme.size(sorter.clip.size)].join(" · ") : ""
                    color: Theme.muted
                    elide: Text.ElideRight
                    font.family: Theme.font
                    font.pixelSize: 14
                }
            }
            PushButton {
                implicitHeight: 46
                iconName: "trash"
                text: "Jeter"
                shortcut: "←"
                focusPolicy: Qt.NoFocus
                onClicked: sorter.decide("trash")
            }
            PushButton {
                implicitHeight: 46
                iconName: "star"
                text: "Favori"
                shortcut: "↑"
                focusPolicy: Qt.NoFocus
                onClicked: sorter.decide("fav")
            }
            PushButton {
                implicitHeight: 46
                primary: true
                iconName: "check"
                text: "Garder"
                shortcut: "→"
                focusPolicy: Qt.NoFocus
                onClicked: sorter.decide("keep")
            }
        }
        TriageRecap {
            visible: sorter.finished
            Layout.fillWidth: true
            Layout.fillHeight: true
            triage: sorter
        }
        Row {
            id: steps
            Layout.fillWidth: true
            Layout.leftMargin: 22
            Layout.rightMargin: 22
            Layout.bottomMargin: 20
            spacing: 4
            Repeater {
                model: sorter.clips.length
                Rectangle {
                    required property int index
                    readonly property string done: sorter.choices[index] || ""
                    width: (steps.width - 4 * (sorter.clips.length - 1)) / Math.max(1, sorter.clips.length)
                    height: 4
                    radius: 2
                    color: done === "trash" ? "#8a3f44" : done === "fav" ? Theme.accent : done ? "#73737c" : Theme.raised
                    Rectangle {
                        visible: parent.index === sorter.index
                        width: player.duration > 0 ? parent.width * player.position / player.duration : 0
                        height: 4
                        radius: 2
                        color: Theme.text
                    }
                }
            }
        }
    }
}
