import QtQuick
import QtMultimedia
import ClipForge.Playback 1.0
import "../../theme"
import "../../shared"
import "../../shared/zoom.js" as Zoom
import "../controls"

// The video, with the crop frame and the watermark where the export will put them.
Item {
    id: stage
    required property var view
    readonly property alias player: player
    readonly property alias audio: playback
    property bool releasing: false
    property var whenReleased: null
    property real resumeAt: 0

    // The file cannot be renamed while the players hold it.
    function release(then) {
        resumeAt = view.now;
        whenReleased = then;
        player.stop();
        releasing = true;
        letGo.start();
    }
    Timer {
        id: letGo
        interval: 180
        onTriggered: {
            const then = stage.whenReleased, at = stage.resumeAt;
            stage.whenReleased = null;
            then();
            stage.releasing = false;
            view.transport.now = at;
            back.start();
        }
    }
    Timer {
        id: back
        interval: 250
        onTriggered: {
            player.pause();
            view.transport.seek(stage.resumeAt);
        }
    }
    Rectangle {
        anchors.fill: parent
        color: window.immersive ? "#000000" : "transparent"
    }
    Item {
        id: frame
        anchors.centerIn: parent
        readonly property real shape: output.sourceRect.width > 0 ? output.sourceRect.width / output.sourceRect.height : 16 / 9
        width: Math.min(parent.width, parent.height * shape)
        height: width / shape
        clip: true
        Rectangle {
            anchors.fill: parent
            color: "#000000"
        }
        Image { // shown at once while the decoder opens the file
            anchors.fill: parent
            visible: player.position === 0 && !stage.view.playing
            source: stage.view.clip.thumbnail ? window.fileUrl(stage.view.clip.thumbnail) : ""
            fillMode: Image.PreserveAspectFit
            asynchronous: true
        }
        VideoOutput {
            id: output
            anchors.fill: parent
            fillMode: VideoOutput.PreserveAspectFit
            readonly property var piece: stage.view.pieces.find(p => p.keep && p.zoom > 1 && stage.view.now >= p.a && stage.view.now < p.b) || null
            readonly property real punch: Zoom.scale(piece, stage.view.now)
            transform: Scale {
                origin.x: (output.piece ? output.piece.zoomX : 0.5) * output.width
                origin.y: (output.piece ? output.piece.zoomY : 0.5) * output.height
                xScale: output.punch
                yScale: output.punch
            }
        }
        MediaPlayer {
            id: player
            objectName: "clipPlayer"
            source: stage.releasing ? "" : window.fileUrl(appController.playable(appController.selected.path || ""))
            videoOutput: output
        }
        PlaybackAudio {
            id: playback
            objectName: "playbackAudio"
            mediaPlayer: player
            volume: stage.view.muted ? 0 : stage.view.listening * (stage.view.separateAudio ? 1 : stage.view.volume)
        }
        TapHandler {
            onTapped: {
                stage.view.transport.toggle();
                if (tapCount === 2) {
                    stage.view.transport.toggle();
                    window.setImmersive(!window.immersive);
                }
            }
        }
        CropLayer {
            id: crop
            anchors.fill: parent
            visible: stage.view.ratio !== "source" && !window.immersive
            ratio: stage.view.ratio
            shape: frame.shape
        }
        CaptionLayer { // inside the exported frame
            x: crop.boxX
            y: crop.boxY
            width: crop.boxWidth
            height: crop.boxHeight
            at: stage.view.now
            current: stage.view.caption
            editable: !window.immersive
            onPicked: index => {
                stage.view.transport.pause();
                stage.view.caption = index;
            }
        }
        Image { // the export draws the same badge
            visible: stage.view.watermark
            readonly property real edge: crop.boxHeight * 0.025
            readonly property bool atRight: stage.view.corner % 2 === 1
            readonly property bool atBottom: stage.view.corner >= 2
            width: implicitWidth / Math.max(1, implicitHeight) * height
            height: Math.max(18, crop.boxHeight * 0.06)
            x: atRight ? crop.boxX + crop.boxWidth - width - edge : crop.boxX + edge
            y: atBottom ? crop.boxY + crop.boxHeight - height - edge : crop.boxY + edge
            source: "qrc:/assets/branding/clipforge-logo-rond.png"
            fillMode: Image.PreserveAspectFit
            smooth: true
            mipmap: true
        }
        Rectangle { // rounded corners
            visible: !window.immersive
            anchors.fill: parent
            anchors.margins: -6
            color: "transparent"
            radius: Theme.radiusSm + 6
            border.width: 6
            border.color: Theme.canvas
        }
    }
    Rectangle {
        anchors.centerIn: parent
        width: 64
        height: 64
        radius: 32
        color: "#cc0c0c0e"
        opacity: !stage.view.playing && !crop.active && player.error === MediaPlayer.NoError ? 1 : 0
        Behavior on opacity {
            NumberAnimation {
                duration: Theme.time(140)
            }
        }
        Icon {
            anchors.centerIn: parent
            anchors.horizontalCenterOffset: 1
            name: "play"
            size: 28
            color: Theme.text
        }
    }
    Text {
        visible: player.error !== MediaPlayer.NoError || playback.error.length > 0
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 16
        horizontalAlignment: Text.AlignHCenter
        text: player.error !== MediaPlayer.NoError ? "Lecture impossible : " + player.errorString : playback.error
        color: Theme.danger
        wrapMode: Text.Wrap
        font.family: Theme.font
        font.pixelSize: 14
    }
    // Entering or leaving fullscreen recreates the surface: a paused video stays black until a new frame arrives.
    Connections {
        target: window
        function onImmersiveChanged() {
            redraw.restart();
        }
    }
    Timer {
        id: redraw
        interval: 250
        onTriggered: if (!stage.view.playing)
            playback.seek(player.position)
    }
    ImmersiveBar {
        anchors.fill: parent
        visible: window.immersive
        view: stage.view
    }
}
