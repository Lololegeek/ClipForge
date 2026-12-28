import QtQuick
import QtMultimedia
import "cuts.js" as Cuts

// Playback of the montage: follows the kept pieces in their final order, at their own speed.
QtObject {
    id: transport
    required property var player
    required property var audio
    property var pieces: []
    property real duration: 0
    property real now: 0          // seconds in the source, interpolated between two player updates
    property var playingPiece: null
    readonly property bool playing: player.playbackState === MediaPlayer.PlayingState

    property real base: 0
    property real since: 0
    property real target: -1      // position asked for and not reached yet
    property bool startWhenReady: false

    function reset() {
        now = 0;
        target = -1;
        playingPiece = null;
        startWhenReady = true;
        if (player.mediaStatus === MediaPlayer.LoadedMedia || player.mediaStatus === MediaPlayer.BufferedMedia)
            begin();
    }
    function begin() {
        startWhenReady = false;
        const first = Cuts.kept(pieces)[0];
        if (first && first.a > 0.05)
            seek(first.a);
        play();
    }
    function seek(seconds) {
        const t = Math.max(0, Math.min(duration - 0.02, seconds));
        now = base = target = t;
        since = Date.now();
        playingPiece = null;
        audio.seek(Math.round(t * 1000));
    }
    function pause() {
        player.pause();
    }
    function play() {
        const list = Cuts.kept(pieces), last = list[list.length - 1];
        if (last && now >= last.b - 0.06)
            seek(list[0].a);
        player.play();
    }
    function toggle() {
        playing ? pause() : play();
    }
    function step(seconds) {
        seek(now + seconds);
    }
    function follow() {
        if (!playing || !pieces.length)
            return;
        const at = pieces[Cuts.indexAt(pieces, now)];
        let piece = playingPiece;
        if (!piece || pieces.indexOf(piece) < 0)
            piece = at.keep ? at : null;
        if (!piece) { // started on a removed part: go to what comes next
            const next = pieces.find(p => p.keep && p.a >= at.a) || null;
            return next ? enter(next) : pause();
        }
        playingPiece = piece;
        if (Math.abs(player.playbackRate - piece.speed) > 0.001)
            player.playbackRate = piece.speed;
        if (now < piece.b - 0.02)
            return;
        const next = Cuts.following(pieces, piece);
        if (!next) {
            pause();
            now = Math.min(now, piece.b);
        } else if (Math.abs(next.a - piece.b) < 0.02) {
            playingPiece = next;
        } else {
            enter(next);
        }
    }
    function enter(piece) {
        seek(piece.a + 0.001);
        playingPiece = piece;
    }
    onPlayingChanged: {
        base = now;
        since = Date.now();
        if (!playing)
            playingPiece = null;
    }
    property FrameAnimation frames: FrameAnimation {
        running: transport.playing
        onTriggered: {
            if (transport.target < 0)
                transport.now = Math.min(transport.duration, transport.base + Math.min(0.4, (Date.now() - transport.since) / 1000) * transport.player.playbackRate);
            transport.follow();
        }
    }
    property Connections source: Connections {
        target: transport.player
        function onPositionChanged() {
            const t = transport.player.position / 1000;
            if (transport.target >= 0) {
                // Updates sent before the jump still carry the old position.
                if (Math.abs(t - transport.target) > 0.4 && Date.now() - transport.since < 700)
                    return;
                transport.target = -1;
            }
            transport.base = t;
            transport.since = Date.now();
            if (!transport.playing && Math.abs(t - transport.now) > 0.06)
                transport.now = t;
        }
        function onMediaStatusChanged() {
            const s = transport.player.mediaStatus;
            if (transport.startWhenReady && (s === MediaPlayer.LoadedMedia || s === MediaPlayer.BufferedMedia))
                transport.begin();
        }
    }
}
