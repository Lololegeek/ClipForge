import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtMultimedia
import ClipForge.Playback 1.0
import "../theme"
import "../components"
import "../shared"
import "../shared/zoom.js" as Zoom

Flickable {
    id: scroller
    contentWidth: width
    contentHeight: Math.max(height, editor.implicitHeight)
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar {
        policy: scroller.contentHeight > scroller.height + 1 ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
    }
ColumnLayout {
    id: editor
    width: scroller.width - (scroller.contentHeight > scroller.height + 1 ? 14 : 0)
    height: scroller.contentHeight
    spacing: 16
    readonly property bool hasClip: !!appController.selected.path
    readonly property var speeds: [0.25, 0.5, 1, 2, 4]
    readonly property real clipLength: Math.max(0, Number(appController.selected.duration || player.duration / 1000))
    property real inPoint: 0
    property real outPoint: Number(appController.selected.duration || 0)
    // Set while "Lire le passage" plays the selected range; playback pauses at the out point.
    property bool previewing: false
    property real volumeBeforeMute: 1
    property bool cropping: false
    // Texts: panel shown, and index of the selected one.
    property bool writing: false
    property int caption: -1
    readonly property real now: player.position / 1000
    // Slow motion goes on the kill next to the playhead, else where the playhead is.
    readonly property real focusAt: {
        const near = kills.filter(k => Math.abs(k - now) < 1.5).sort((a, b) => Math.abs(a - now) - Math.abs(b - now));
        return near.length ? near[0] : now;
    }
    readonly property bool focused: {
        appController.segments; // follows the montage
        return appController.killFocused(focusAt);
    }
    // Editing tools are shown only in "Modifier" mode and never in fullscreen.
    readonly property bool tools: window.editorEditing && !window.immersive
    onToolsChanged: if (!tools)
        cropping = writing = false
    readonly property var markers: appController.selected.markers || []
    readonly property var kills: appController.selected.kills || []
    readonly property var moments: markers.concat(kills)
    readonly property bool separateAudio: (appController.edit.audioTracks || 1) >= 3
    readonly property bool separateVoice: (appController.edit.audioTracks || 1) >= 4
    // Export presets: index 0 uses the manual resolution / FPS / codec choices.
    readonly property var presets: [
        { name: "Personnalisé" },
        { name: "Discord ≤ 10 Mo", format: "mp4", maxMB: 10, fps: 60 },
        { name: "YouTube 1080p60", format: "mp4", height: 1080, fps: 60, crf: 18 },
        { name: "Vertical 9:16", format: "mp4", vertical: true, height: 1920, fps: 60 },
        { name: "Sans perte", format: "mp4", codec: "copy" },
        { name: "GIF animé", format: "gif", height: 360, fps: 15 },
        { name: "WebP animé", format: "webp", height: 480, fps: 20 }
    ]
    function exportOptions() {
        var o = {
            volume: volumeControl.value,
            gameVolume: gameVolume.value,
            micVolume: micVolume.value,
            voiceVolume: voiceVolume.value
        };
        if (preset.currentIndex === 0) {
            o.format = "mp4";
            o.height = [0, 720, 1080, 1440, 2160][resolution.currentIndex];
            o.fps = [30, 60, 120][fps.currentIndex];
            o.codec = codec.currentIndex === 0 ? "h264" : "hevc";
            return o;
        }
        var p = presets[preset.currentIndex];
        for (var k in p)
            if (k !== "name")
                o[k] = p[k];
        return o;
    }
    function withWatermark(o) {
        o.watermark = watermarkBox.checked;
        o.watermarkCorner = watermarkCorner.currentIndex;
        o.normalize = normalizeBox.checked;
        return o;
    }
    readonly property bool lossless: presets[preset.currentIndex].codec === "copy"
    // Why the montage cannot be copied without encoding; "" when it can.
    readonly property string obstacle: {
        if (appController.edit.lossless)
            return appController.edit.lossless;
        const levels = separateAudio ? [gameVolume.value, micVolume.value].concat(separateVoice ? [voiceVolume.value] : []) : [volumeControl.value];
        if (levels.some(v => Math.abs(v - 1) > 0.001) || normalizeBox.checked)
            return "Le réglage du son demande un export normal.";
        return watermarkBox.checked ? "Le watermark demande un export normal." : "";
    }
    function nextMarker(forward) {
        var now = player.position / 1000, best = -1;
        for (var i = 0; i < moments.length; ++i) {
            var m = moments[i];
            if (forward ? (m > now + 0.2 && (best < 0 || m < best)) : (m < now - 0.2 && (best < 0 || m > best)))
                best = m;
        }
        if (best >= 0)
            seekTo(best);
    }
    readonly property real outputSeconds: {
        var total = 0;
        for (var i = 0; i < appController.segments.length; ++i) {
            var s = appController.segments[i];
            total += (s.out - s.in) / s.speed;
        }
        return total;
    }
    onInPointChanged: if (trimRange)
        trimRange.first.value = inPoint
    onOutPointChanged: if (trimRange)
        trimRange.second.value = outPoint
    function seekTo(seconds) {
        var ms = Math.round(Math.max(0, Math.min(player.duration, seconds * 1000)));
        playback.seek(ms);
    }
    function togglePlay() {
        if (!hasClip)
            return;
        previewing = false;
        player.playbackState === MediaPlayer.PlayingState ? player.pause() : player.play();
    }
    function previewRange() {
        if (!hasClip || outPoint <= inPoint)
            return;
        seekTo(inPoint);
        previewing = true;
        player.play();
    }
    function setIn() {
        if (!hasClip)
            return;
        inPoint = Math.min(player.position / 1000, Math.max(0, outPoint - 0.1));
    }
    function setOut() {
        if (!hasClip)
            return;
        outPoint = Math.max(player.position / 1000, inPoint + 0.1);
    }

    // Switching to or from fullscreen recreates the render surface; a paused video then stays black
    // until a new frame arrives, so re-seek to the current position to push one.
    Connections {
        target: window
        function onImmersiveChanged() {
            redraw.restart();
        }
    }
    Timer {
        id: redraw
        interval: 250
        onTriggered: {
            if (editor.hasClip && player.playbackState !== MediaPlayer.PlayingState)
                playback.seek(player.position);
        }
    }
    Shortcut {
        sequence: "Space"
        enabled: editor.hasClip
        onActivated: editor.togglePlay()
    }
    Shortcut {
        sequence: "I"
        enabled: editor.hasClip && editor.tools
        onActivated: editor.setIn()
    }
    Shortcut {
        sequence: "O"
        enabled: editor.hasClip && editor.tools
        onActivated: editor.setOut()
    }
    Shortcut {
        sequence: "P"
        enabled: editor.hasClip && editor.tools
        onActivated: editor.previewRange()
    }
    Shortcut {
        sequence: "Left"
        enabled: editor.hasClip
        onActivated: editor.seekTo(player.position / 1000 - 1)
    }
    Shortcut {
        sequence: "Right"
        enabled: editor.hasClip
        onActivated: editor.seekTo(player.position / 1000 + 1)
    }
    Shortcut {
        sequence: "Shift+Left"
        enabled: editor.hasClip
        onActivated: editor.seekTo(player.position / 1000 - 5)
    }
    Shortcut {
        sequence: "Shift+Right"
        enabled: editor.hasClip
        onActivated: editor.seekTo(player.position / 1000 + 5)
    }
    Shortcut {
        sequence: "Home"
        enabled: editor.hasClip && editor.tools
        onActivated: editor.seekTo(editor.inPoint)
    }
    Shortcut {
        sequence: "End"
        enabled: editor.hasClip && editor.tools
        onActivated: editor.seekTo(editor.outPoint)
    }
    Shortcut {
        sequence: ","
        enabled: editor.hasClip
        onActivated: {
            player.pause();
            editor.seekTo(player.position / 1000 - 1 / 30);
        }
    }
    Shortcut {
        sequence: "."
        enabled: editor.hasClip
        onActivated: {
            player.pause();
            editor.seekTo(player.position / 1000 + 1 / 30);
        }
    }
    Shortcut {
        sequence: "M"
        enabled: editor.hasClip
        onActivated: {
            if (volumeControl.value > 0) {
                editor.volumeBeforeMute = volumeControl.value;
                volumeControl.value = 0;
            } else {
                volumeControl.value = editor.volumeBeforeMute;
            }
        }
    }
    Shortcut {
        sequence: "N"
        enabled: editor.hasClip && editor.moments.length > 0
        onActivated: editor.nextMarker(true)
    }
    Shortcut {
        sequence: "Shift+N"
        enabled: editor.hasClip && editor.moments.length > 0
        onActivated: editor.nextMarker(false)
    }
    Shortcut {
        sequence: "Escape"
        enabled: editor.cropping
        onActivated: editor.cropping = false
    }
    Shortcut {
        sequence: "F"
        enabled: editor.hasClip
        onActivated: window.setImmersive(!window.immersive)
    }
    Shortcut {
        sequence: "Escape"
        enabled: window.immersive
        onActivated: window.setImmersive(false)
    }
    Shortcut {
        sequences: [StandardKey.Undo]
        enabled: appController.canUndo && editor.tools
        onActivated: appController.undo()
    }
    Shortcut {
        sequences: [StandardKey.Redo]
        enabled: appController.canRedo && editor.tools
        onActivated: appController.redo()
    }

    RowLayout {
        visible: !window.immersive
        Layout.fillWidth: true
        spacing: 8
        Text {
            text: "Éditeur"
            color: Theme.text
            font.pixelSize: 28
            font.weight: Font.DemiBold
        }
        Item {
            Layout.preferredWidth: 16
        }
        // Watch / edit switch.
        Rectangle {
            implicitWidth: modeRow.implicitWidth + 8
            implicitHeight: 40
            radius: Theme.radiusSm
            color: Theme.surface
            Row {
                id: modeRow
                anchors.centerIn: parent
                spacing: 4
                Repeater {
                    model: ["Regarder", "Modifier"]
                    delegate: ActionButton {
                        required property string modelData
                        required property int index
                        implicitHeight: 32
                        text: modelData
                        primary: window.editorEditing === (index === 1)
                        onClicked: window.editorEditing = index === 1
                    }
                }
            }
        }
        Item {
            Layout.fillWidth: true
        }
        ActionButton {
            visible: window.editorEditing
            text: "Ouvrir un projet"
            onClicked: {
                window.editorEditing = true;
                appController.loadProject();
            }
        }
        ActionButton {
            visible: window.editorEditing
            text: "Enregistrer le projet"
            enabled: editor.hasClip
            onClicked: appController.saveProject()
        }
    }
    RowLayout {
        visible: !window.immersive
        Layout.fillWidth: true
        spacing: 12
        Text {
            text: appController.selected.name || "Choisis un clip dans la bibliothèque pour commencer."
            color: Theme.secondary
            elide: Text.ElideRight
            Layout.fillWidth: true
        }
        Text {
            visible: editor.hasClip
            text: editor.tools ? "Espace lire · I / O entrée / sortie · P aperçu · ← → 1 s (Maj 5 s) · , . image · M muet · N marqueur" : "Espace lire · ← → 1 s (Maj 5 s) · F plein écran · M muet"
            color: Theme.secondary
            opacity: 0.8
            font.pixelSize: 11
        }
    }
    Text {
        visible: playback.error.length > 0
        text: playback.error
        color: Theme.danger
        Layout.fillWidth: true
        wrapMode: Text.Wrap
        font.pixelSize: 12
    }
    Rectangle {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.minimumHeight: window.immersive ? 150 : 300
        Layout.preferredHeight: window.immersive ? -1 : Math.max(300, scroller.height * 0.64)
        color: window.immersive ? "#000000" : "#07080d"
        radius: window.immersive ? 0 : Theme.radiusSm
        // The library thumbnail shows instantly while the decoder opens the file.
        Image {
            anchors.fill: parent
            visible: editor.hasClip && player.playbackState === MediaPlayer.StoppedState && player.position === 0
            source: appController.selected.thumbnail ? window.fileUrl(appController.selected.thumbnail) : ""
            fillMode: Image.PreserveAspectFit
            asynchronous: true
            cache: true
        }
        VideoOutput {
            id: output
            anchors.fill: parent
            fillMode: VideoOutput.PreserveAspectFit
            readonly property var zoomed: editor.tools ? appController.segments.find(s => s.zoom > 1 && editor.now >= s.in && editor.now < s.out) || null : null
            readonly property real punch: zoomed ? Zoom.scale({ a: zoomed.in, b: zoomed.out, speed: zoomed.speed, zoom: zoomed.zoom }, editor.now) : 1
            transform: Scale {
                origin.x: output.contentRect.x + (output.zoomed ? output.zoomed.zoomX : 0.5) * output.contentRect.width
                origin.y: output.contentRect.y + (output.zoomed ? output.zoomed.zoomY : 0.5) * output.contentRect.height
                xScale: output.punch
                yScale: output.punch
            }
        }
        MediaPlayer {
            id: player
            objectName: "clipPlayer"
            // A .cfclip plays from a cached copy of its video; other clips play directly.
            source: window.fileUrl(appController.playable(appController.selected.path || ""))
            videoOutput: output
            onDurationChanged: function (duration) {
                if (duration > 0)
                    editor.outPoint = duration / 1000;
            }
            onPositionChanged: function (position) {
                if (editor.previewing && position >= editor.outPoint * 1000) {
                    editor.previewing = false;
                    player.pause();
                }
            }
            onPlaybackStateChanged: if (playbackState !== MediaPlayer.PlayingState)
                editor.previewing = false
        }
        PlaybackAudio {
            id: playback
            objectName: "playbackAudio"
            mediaPlayer: player
            volume: volumeControl.value
        }
        TapHandler {
            enabled: editor.hasClip && !editor.cropping
            // A double click toggles fullscreen and cancels the play/pause of its first click.
            onTapped: function (eventPoint, button) {
                editor.togglePlay();
                if (tapCount === 2) {
                    editor.togglePlay();
                    window.setImmersive(!window.immersive);
                }
            }
        }
        Item {
            id: cropLayer
            // Normalised crop being edited; committed to the project when a drag ends.
            property real cx: 0
            property real cy: 0
            property real cw: 1
            property real ch: 1
            property real startX: 0
            property real startY: 0
            property real startW: 1
            property real startH: 1
            visible: editor.hasClip && editor.tools && (editor.cropping || !!appController.edit.cropped)
            x: output.contentRect.x
            y: output.contentRect.y
            width: output.contentRect.width
            height: output.contentRect.height
            function sync() {
                var c = appController.edit.crop || [0, 0, 1, 1];
                cx = c[0];
                cy = c[1];
                cw = c[2];
                ch = c[3];
            }
            function commit() {
                appController.setCrop(cx, cy, cw, ch);
            }
            // Width / height of the crop in pixels for the chosen aspect, 0 when free.
            function ratio() {
                return [0, 16 / 9, 9 / 16, 1][aspect.currentIndex];
            }
            function applyRatio() {
                var r = ratio();
                if (r <= 0 || width <= 0 || height <= 0)
                    return;
                ch = Math.min(1, cw * width / r / height);
                cw = Math.min(cw, ch * height * r / width);
                cx = Math.max(0, Math.min(cx, 1 - cw));
                cy = Math.max(0, Math.min(cy, 1 - ch));
                commit();
            }
            Component.onCompleted: sync()
            Connections {
                target: appController
                function onEditChanged() {
                    if (!moveDrag.active && !sizeDrag.active)
                        cropLayer.sync();
                }
            }
            // Dimmed area outside the crop.
            Rectangle {
                width: parent.width
                height: cropBox.y
                color: "#a0000000"
            }
            Rectangle {
                y: cropBox.y + cropBox.height
                width: parent.width
                height: parent.height - y
                color: "#a0000000"
            }
            Rectangle {
                y: cropBox.y
                width: cropBox.x
                height: cropBox.height
                color: "#a0000000"
            }
            Rectangle {
                x: cropBox.x + cropBox.width
                y: cropBox.y
                width: parent.width - x
                height: cropBox.height
                color: "#a0000000"
            }
            Rectangle {
                id: cropBox
                x: cropLayer.cx * cropLayer.width
                y: cropLayer.cy * cropLayer.height
                width: cropLayer.cw * cropLayer.width
                height: cropLayer.ch * cropLayer.height
                color: "transparent"
                border.color: Theme.accent
                border.width: editor.cropping ? 2 : 1
                DragHandler {
                    id: moveDrag
                    enabled: editor.cropping
                    target: null
                    cursorShape: Qt.SizeAllCursor
                    onActiveChanged: {
                        if (active) {
                            cropLayer.startX = cropLayer.cx;
                            cropLayer.startY = cropLayer.cy;
                        } else {
                            cropLayer.commit();
                        }
                    }
                    onTranslationChanged: if (active) {
                        cropLayer.cx = Math.max(0, Math.min(1 - cropLayer.cw, cropLayer.startX + translation.x / cropLayer.width));
                        cropLayer.cy = Math.max(0, Math.min(1 - cropLayer.ch, cropLayer.startY + translation.y / cropLayer.height));
                    }
                }
                Rectangle {
                    visible: editor.cropping
                    width: 16
                    height: 16
                    radius: 3
                    x: parent.width - width / 2
                    y: parent.height - height / 2
                    color: Theme.accent
                    border.color: Theme.text
                    DragHandler {
                        id: sizeDrag
                        target: null
                        cursorShape: Qt.SizeFDiagCursor
                        onActiveChanged: {
                            if (active) {
                                cropLayer.startW = cropLayer.cw;
                                cropLayer.startH = cropLayer.ch;
                            } else {
                                cropLayer.commit();
                            }
                        }
                        onTranslationChanged: if (active) {
                            var w = Math.max(0.05, Math.min(1 - cropLayer.cx, cropLayer.startW + translation.x / cropLayer.width));
                            var h = Math.max(0.05, Math.min(1 - cropLayer.cy, cropLayer.startH + translation.y / cropLayer.height));
                            var r = cropLayer.ratio();
                            if (r > 0) {
                                h = w * cropLayer.width / r / cropLayer.height;
                                if (cropLayer.cy + h > 1) {
                                    h = 1 - cropLayer.cy;
                                    w = h * cropLayer.height * r / cropLayer.width;
                                }
                            }
                            cropLayer.cw = w;
                            cropLayer.ch = h;
                        }
                    }
                }
            }
        }
        CaptionLayer { // inside the exported frame
            visible: editor.tools
            x: cropLayer.x + cropLayer.cx * cropLayer.width
            y: cropLayer.y + cropLayer.cy * cropLayer.height
            width: cropLayer.cw * cropLayer.width
            height: cropLayer.ch * cropLayer.height
            at: editor.now
            current: editor.writing ? editor.caption : -1
            editable: !editor.cropping
            onPicked: index => {
                player.pause();
                editor.writing = true;
                editor.caption = index;
            }
        }
        Text {
            visible: !editor.hasClip
            anchors.centerIn: parent
            text: "Aucune vidéo ouverte"
            color: Theme.secondary
        }
        Text {
            visible: player.error !== MediaPlayer.NoError
            anchors.centerIn: parent
            width: parent.width - 40
            text: "Lecture impossible : " + player.errorString
            color: Theme.danger
            wrapMode: Text.Wrap
        }
    }
    RowLayout {
        Layout.fillWidth: true
        Layout.leftMargin: window.immersive ? 16 : 0
        Layout.rightMargin: window.immersive ? 16 : 0
        Layout.bottomMargin: window.immersive ? 14 : 0
        ActionButton {
            text: player.playbackState === MediaPlayer.PlayingState ? "Pause" : "Lire"
            enabled: editor.hasClip
            onClicked: editor.togglePlay()
        }
        Text {
            text: Theme.duration(player.position / 1000, true) + " / " + Theme.duration(player.duration / 1000, true)
            color: Theme.text
            font.family: Theme.mono
            Layout.preferredWidth: 130
            horizontalAlignment: Text.AlignHCenter
        }
        CSlider {
            id: seekBar
            Layout.fillWidth: true
            from: 0
            to: Math.max(1, player.duration)
            value: player.position
            onMoved: playback.seek(value)
            KillTicks {
                anchors.verticalCenter: parent.verticalCenter
                x: parent.leftPadding + 12
                width: parent.availableWidth - 24
                height: 14
                kills: editor.kills
                duration: editor.clipLength
            }
        }
        CCombo {
            id: speed
            implicitWidth: 96
            model: ["0.25×", "0.5×", "1×", "2×", "4×"]
            currentIndex: 2
            onActivated: player.playbackRate = editor.speeds[currentIndex]
        }
        Text {
            text: volumeControl.value > 0 ? "Son " + Math.round(volumeControl.value * 100) + " %" : "Muet"
            color: Theme.secondary
            font.pixelSize: 12
            Layout.preferredWidth: 58
            horizontalAlignment: Text.AlignRight
        }
        CSlider {
            id: volumeControl
            from: 0
            to: 2
            value: 1
            stepSize: 0.05
            Layout.preferredWidth: 90
        }
        ActionButton {
            text: "Capturer"
            enabled: editor.hasClip
            onClicked: appController.captureFrame(player.position / 1000)
        }
        ActionButton {
            text: window.immersive ? "Quitter" : "Plein écran"
            enabled: editor.hasClip
            onClicked: window.setImmersive(!window.immersive)
        }
    }
    RowLayout {
        Layout.fillWidth: true
        spacing: 8
        visible: editor.hasClip && editor.tools
        ActionButton {
            text: editor.cropping ? "Terminer le recadrage" : appController.edit.cropped ? "Modifier le recadrage" : "Recadrer"
            primary: editor.cropping
            onClicked: {
                if (!editor.cropping)
                    cropLayer.sync();
                editor.cropping = !editor.cropping;
            }
        }
        CCombo {
            id: aspect
            visible: editor.cropping
            implicitWidth: 110
            model: ["Libre", "16:9", "9:16", "1:1"]
            onActivated: cropLayer.applyRatio()
        }
        ActionButton {
            visible: !!appController.edit.cropped
            text: "Retirer le recadrage"
            onClicked: appController.setCrop(0, 0, 1, 1)
        }
        ActionButton {
            text: editor.focused ? "Enlever le ralenti" : editor.focusAt !== editor.now ? "Ralentir ce kill" : "Ralenti et zoom"
            onClicked: {
                const at = editor.focusAt, on = editor.focused;
                if (appController.toggleKillFocus(at) && !on)
                    editor.seekTo(at - 1.4);
            }
        }
        ActionButton {
            text: editor.writing ? "Terminer les textes" : appController.captions.length ? "Textes (" + appController.captions.length + ")" : "Textes et sous-titres"
            primary: editor.writing
            onClicked: {
                editor.writing = !editor.writing;
                if (editor.writing && !appController.captions.length)
                    player.pause();
            }
        }
        Text {
            visible: editor.cropping
            text: "Glisse le cadre pour le déplacer, la poignée pour le redimensionner."
            color: Theme.secondary
            font.pixelSize: 12
        }
        Item {
            Layout.fillWidth: true
        }
        Text {
            visible: editor.moments.length > 0
            text: [editor.kills.length ? editor.kills.length + (editor.kills.length > 1 ? " kills" : " kill") : "", editor.markers.length ? editor.markers.length + (editor.markers.length > 1 ? " marqueurs" : " marqueur") : ""].filter(t => t).join(" · ") + " · N / Maj+N pour y aller"
            color: Theme.secondary
            font.pixelSize: 12
        }
    }
    Rectangle {
        id: captionPanel
        function show() { // the page is taller than the window: bring the panel in, the video stays above it
            if (visible)
                scroller.contentY = Math.max(scroller.contentY, Math.min(scroller.contentHeight, y + height + 8) - scroller.height);
        }
        onVisibleChanged: Qt.callLater(show)
        onHeightChanged: Qt.callLater(show)
        visible: editor.writing && editor.tools && editor.hasClip
        Layout.fillWidth: true
        implicitHeight: captionEditor.implicitHeight + 24
        radius: Theme.radiusSm
        color: Theme.navigation
        CaptionEditor {
            id: captionEditor
            x: 12
            y: 12
            width: parent.width - 24
            at: editor.now
            duration: editor.clipLength
            current: editor.caption
            onCurrentChanged: {
                editor.caption = current;
                current = Qt.binding(() => editor.caption);
            }
            onSeekRequested: s => editor.seekTo(s)
        }
    }
    RangeSlider {
        id: trimRange
        Layout.fillWidth: true
        implicitHeight: 32
        visible: editor.tools
        enabled: editor.hasClip
        from: 0
        to: Math.max(1, editor.clipLength)
        onToChanged: Qt.callLater(function () {
            trimRange.first.value = editor.inPoint;
            trimRange.second.value = editor.outPoint;
        })
        first.value: editor.inPoint
        second.value: editor.outPoint
        first.onMoved: editor.inPoint = first.value
        second.onMoved: editor.outPoint = second.value
        background: Rectangle {
            x: trimRange.leftPadding
            y: trimRange.topPadding + trimRange.availableHeight / 2 - height / 2
            width: trimRange.availableWidth
            height: 8
            radius: 4
            color: Theme.line
            Rectangle {
                x: trimRange.first.visualPosition * parent.width
                width: (trimRange.second.visualPosition - trimRange.first.visualPosition) * parent.width
                height: parent.height
                radius: 4
                color: Theme.accentSurface
                border.color: Theme.accent
            }
            Repeater {
                model: editor.markers
                Rectangle {
                    required property var modelData
                    x: modelData / Math.max(1, editor.clipLength) * parent.width - 2
                    y: -7
                    width: 4
                    height: parent.height + 14
                    radius: 2
                    color: Theme.success
                }
            }
            KillTicks {
                y: -7
                width: parent.width
                height: parent.height + 14
                kills: editor.kills
                duration: editor.clipLength
            }
            // Playhead within the trim track.
            Rectangle {
                x: (player.duration > 0 ? player.position / player.duration : 0) * parent.width - 1
                y: -4
                width: 2
                height: parent.height + 8
                color: Theme.text
                opacity: 0.7
            }
        }
        first.handle: Rectangle {
            x: trimRange.leftPadding + trimRange.first.visualPosition * (trimRange.availableWidth - width)
            y: trimRange.topPadding + (trimRange.availableHeight - height) / 2
            width: 10
            height: 24
            radius: 3
            color: Theme.accent
            border.width: trimRange.first.handle.activeFocus || trimRange.first.pressed ? 2 : 0
            border.color: Theme.text
        }
        second.handle: Rectangle {
            x: trimRange.leftPadding + trimRange.second.visualPosition * (trimRange.availableWidth - width)
            y: trimRange.topPadding + (trimRange.availableHeight - height) / 2
            width: 10
            height: 24
            radius: 3
            color: Theme.accent
            border.width: trimRange.second.handle.activeFocus || trimRange.second.pressed ? 2 : 0
            border.color: Theme.text
        }
    }
    RowLayout {
        visible: editor.tools
        Layout.fillWidth: true
        spacing: 8
        ActionButton {
            text: "Entrée ici"
            onClicked: editor.setIn()
            enabled: editor.hasClip
        }
        Text {
            text: Theme.duration(editor.inPoint, true)
            color: Theme.secondary
            font.family: Theme.mono
        }
        ActionButton {
            text: "Sortie ici"
            onClicked: editor.setOut()
            enabled: editor.hasClip
        }
        Text {
            text: Theme.duration(editor.outPoint, true)
            color: Theme.secondary
            font.family: Theme.mono
        }
        Text {
            text: "· " + Theme.duration(Math.max(0, editor.outPoint - editor.inPoint), true)
            color: Theme.accent
            font.family: Theme.mono
        }
        ActionButton {
            text: editor.previewing ? "Aperçu…" : "Lire le passage"
            enabled: editor.hasClip && editor.outPoint > editor.inPoint
            onClicked: editor.previewRange()
        }
        Item {
            Layout.fillWidth: true
        }
        ActionButton {
            text: "Ajouter"
            enabled: editor.outPoint > editor.inPoint && editor.hasClip
            onClicked: appController.addSegment(editor.inPoint, editor.outPoint, editor.speeds[speed.currentIndex])
        }
        ActionButton {
            text: "Garder ce passage"
            enabled: editor.outPoint > editor.inPoint && editor.hasClip
            primary: true
            onClicked: appController.useSegment(editor.inPoint, editor.outPoint, editor.speeds[speed.currentIndex])
        }
    }
    RowLayout {
        visible: editor.tools
        Text {
            text: "Passages exportés dans cet ordre"
            color: Theme.secondary
            font.pixelSize: 12
        }
        Text {
            visible: appController.segments.length > 0
            text: "· durée finale " + Theme.duration(editor.outputSeconds, true)
            color: Theme.text
            font.family: Theme.mono
            font.pixelSize: 12
        }
        Item {
            Layout.fillWidth: true
        }
        ActionButton {
            text: "Annuler"
            enabled: appController.canUndo
            onClicked: appController.undo()
        }
        ActionButton {
            text: "Rétablir"
            enabled: appController.canRedo
            onClicked: appController.redo()
        }
    }
    ListView {
        visible: editor.tools
        Layout.fillWidth: true
        Layout.preferredHeight: Math.min(88, appController.segments.length * 44)
        clip: true
        model: appController.segments
        spacing: 4
        ScrollBar.vertical: ScrollBar {}
        delegate: Rectangle {
            required property var modelData
            required property int index
            width: ListView.view.width
            height: 40
            color: segmentHover.hovered ? Theme.raised : Theme.surface
            radius: 6
            HoverHandler {
                id: segmentHover
            }
            TapHandler {
                // Clicking a passage loads its range back into the trim controls.
                onTapped: {
                    editor.inPoint = modelData.in;
                    editor.outPoint = modelData.out;
                    editor.seekTo(modelData.in);
                }
            }
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 6
                Text {
                    Layout.fillWidth: true
                    text: (index + 1) + "   " + Theme.duration(modelData.in, true) + " → " + Theme.duration(modelData.out, true) + "   ·   " + modelData.speed + "×" + (modelData.zoom > 1 ? "   ·   zoom " + modelData.zoom + "×" : "")
                    color: Theme.text
                    font.family: Theme.mono
                }
                ActionButton {
                    text: "Retirer"
                    implicitHeight: 30
                    onClicked: appController.removeSegment(index)
                }
            }
        }
    }
    RowLayout {
        visible: editor.tools && editor.separateAudio
        Layout.fillWidth: true
        spacing: 10
        // Clips recorded with separate tracks rebuild their mix from the game and microphone levels.
        Text {
            visible: editor.separateAudio
            text: "Jeu " + Math.round(gameVolume.value * 100) + " %"
            color: Theme.secondary
            Layout.preferredWidth: 80
        }
        CSlider {
            id: gameVolume
            visible: editor.separateAudio
            from: 0
            to: 2
            value: 1
            stepSize: 0.05
            Layout.preferredWidth: 100
        }
        Text {
            visible: editor.separateAudio
            text: "Micro " + Math.round(micVolume.value * 100) + " %"
            color: Theme.secondary
            Layout.preferredWidth: 80
        }
        CSlider {
            id: micVolume
            visible: editor.separateAudio
            from: 0
            to: 2
            value: 1
            stepSize: 0.05
            Layout.preferredWidth: 100
        }
        Text {
            visible: editor.separateVoice
            text: "Discord " + Math.round(voiceVolume.value * 100) + " %"
            color: Theme.secondary
            Layout.preferredWidth: 96
        }
        CSlider {
            id: voiceVolume
            visible: editor.separateVoice
            from: 0
            to: 2
            value: 1
            stepSize: 0.05
            Layout.preferredWidth: 100
        }
        Item {
            Layout.fillWidth: true
        }
    }
    RowLayout {
        visible: editor.tools
        Layout.fillWidth: true
        spacing: 10
        CCombo {
            id: preset
            implicitWidth: 180
            model: editor.presets.map(function (p) {
                return p.name;
            })
        }
        CCombo {
            id: resolution
            visible: preset.currentIndex === 0
            model: ["Source", "720p", "1080p", "1440p", "2160p"]
        }
        CCombo {
            id: fps
            visible: preset.currentIndex === 0
            model: ["30 FPS", "60 FPS", "120 FPS"]
            currentIndex: 1
        }
        CCombo {
            id: codec
            visible: preset.currentIndex === 0
            model: ["H.264", "HEVC"]
        }
        Text {
            visible: preset.currentIndex > 0
            text: ["", "MP4 H.264, débit calculé pour rester sous 10 Mo", "MP4 1080p, 60 FPS, haute qualité", "Recadré au centre en 1080×1920", editor.obstacle || "Copie instantanée, même qualité. Le début peut partir jusqu'à 2 s plus tôt.", "15 FPS, 360p, sans son", "20 FPS, 480p, sans son"][preset.currentIndex]
            color: Theme.secondary
            font.pixelSize: 12
        }
        Item {
            Layout.fillWidth: true
        }
    }
    RowLayout {
        visible: editor.tools
        Layout.fillWidth: true
        spacing: 14
        CCheck {
            id: normalizeBox
            text: "Égaliser le volume"
            checked: false
        }
        CCheck {
            id: watermarkBox
            text: "Watermark"
            checked: false
        }
        CCombo {
            id: watermarkCorner
            visible: watermarkBox.checked
            implicitWidth: 140
            model: ["Haut gauche", "Haut droite", "Bas gauche", "Bas droite"]
            currentIndex: 3
        }
        Item {
            Layout.fillWidth: true
        }
        ActionButton {
            visible: !appController.exportBusy && appController.lastExport.length > 0
            text: "Afficher l'export"
            onClicked: appController.reveal(appController.lastExport)
        }
        ActionButton {
            visible: !appController.exportBusy && appController.lastExport.endsWith(".mp4")
            text: "Vers mon téléphone"
            onClicked: appController.sendToPhone(appController.lastExport)
        }
        ActionButton {
            visible: appController.exportBusy
            text: "Annuler l'export"
            onClicked: appController.cancelExport()
        }
        ActionButton {
            text: appController.exportBusy ? "Export " + Math.round(appController.exportProgress * 100) + " %" : "Exporter en " + ({ gif: "GIF", webp: "WebP" }[editor.presets[preset.currentIndex].format] || "MP4")
            primary: true
            enabled: !appController.exportBusy && appController.segments.length > 0 && !(editor.lossless && editor.obstacle)
            onClicked: appController.exportClip(editor.withWatermark(editor.exportOptions()))
        }
    }
    Rectangle {
        visible: appController.exportBusy && editor.tools
        Layout.fillWidth: true
        Layout.preferredHeight: 4
        radius: 2
        color: Theme.line
        Rectangle {
            width: parent.width * appController.exportProgress
            height: parent.height
            radius: 2
            color: Theme.accent
            Behavior on width {
                NumberAnimation {
                    duration: 150
                }
            }
        }
    }
    Text {
        visible: editor.tools
        Layout.fillWidth: true
        text: "Les modifications ne touchent jamais la vidéo d'origine."
        color: Theme.secondary
        font.pixelSize: 11
    }
    Component.onDestruction: {
        player.stop();
        window.setImmersive(false);
    }
}
}
