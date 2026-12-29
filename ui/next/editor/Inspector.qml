import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../theme"
import "../controls"
import "../../shared"
import "../controls/format.js" as Format
import "cuts.js" as Cuts
import "sharing.js" as Sharing

// Settings of the selected piece and of the whole export.
Rectangle {
    id: side
    required property var view
    readonly property var piece: view.piece
    radius: 12
    color: Theme.navigation
    function setRatio(value) {
        const shape = view.player.videoOutput && view.player.videoOutput.sourceRect.height > 0 ? view.player.videoOutput.sourceRect.width / view.player.videoOutput.sourceRect.height : 16 / 9;
        const r = Sharing.RATIOS.find(x => x.value === value).r;
        view.ratio = value;
        if (value === "source")
            return appController.setCrop(0, 0, 1, 1);
        if (r > 0) {
            const w = Math.min(1, r / shape), h = Math.min(1, shape / r);
            return appController.setCrop((1 - w) / 2, (1 - h) / 2, w, h);
        }
        if (!appController.edit.cropped)
            appController.setCrop(0.1, 0.1, 0.8, 0.8);
    }
    Flickable {
        anchors.fill: parent
        anchors.leftMargin: 16
        contentHeight: column.implicitHeight + 14
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}
        ColumnLayout {
            id: column
            width: parent.width - 16
            spacing: 0
            Section {
                visible: side.view.foreign
                title: "Montage à passages superposés"
                Text {
                    Layout.fillWidth: true
                    text: "Ce projet reprend plusieurs fois le même moment. Il s'exporte tel quel, mais ne peut pas être retouché ici."
                    color: Theme.muted
                    wrapMode: Text.Wrap
                    font.family: Theme.font
                    font.pixelSize: 13
                }
                PushButton {
                    text: "Repartir de la vidéo entière"
                    onClicked: appController.setSegments([{ "in": 0, "out": side.view.duration, speed: 1 }])
                }
            }
            Section {
                visible: !side.view.foreign
                title: side.piece.keep ? "Passage" : "Passage retiré"
                detail: Format.clock(side.piece.a) + " à " + Format.clock(side.piece.b)
                Segmented {
                    Layout.fillWidth: true
                    fill: true
                    color: Theme.canvas
                    enabled: side.piece.keep
                    rows: [0.25, 0.5, 1, 2, 4].map(s => ({ value: s, name: Format.speed(s) }))
                    value: side.piece.speed
                    onPicked: v => side.view.commit(Cuts.setSpeed(side.view.pieces, side.view.current, v), side.view.current)
                }
                RowLayout {
                    Layout.fillWidth: true
                    visible: side.piece.keep
                    Text {
                        Layout.preferredWidth: 46
                        text: "Zoom"
                        color: Theme.secondary
                        font.family: Theme.font
                        font.pixelSize: 13
                    }
                    Segmented {
                        Layout.fillWidth: true
                        fill: true
                        color: Theme.canvas
                        rows: [1, 1.25, 1.5, 2, 3].map(z => ({ value: z, name: z === 1 ? "Non" : Format.speed(z).replace("×", "") }))
                        value: side.piece.zoom
                        onPicked: v => side.view.commit(Cuts.setZoom(side.view.pieces, side.view.current, v, side.piece.zoomX, side.piece.zoomY), side.view.current)
                    }
                }
                ZoomPad {
                    visible: side.piece.keep && side.piece.zoom > 1
                    Layout.fillWidth: true
                    Layout.preferredHeight: width / shape
                    source: side.view.clip.thumbnail || ""
                    video: side.view.player.videoOutput
                    piece: side.piece
                    onAimed: (x, y) => side.view.commit(Cuts.setZoom(side.view.pieces, side.view.current, side.piece.zoom, x, y), side.view.current)
                }
                RowLayout {
                    visible: side.view.kept.length > 1 && side.piece.keep
                    Layout.fillWidth: true
                    spacing: 4
                    Text {
                        Layout.fillWidth: true
                        text: "Place " + (side.piece.rank + 1) + " sur " + side.view.kept.length + " dans la vidéo"
                        color: Theme.secondary
                        font.family: Theme.font
                        font.pixelSize: 13
                    }
                    PushButton {
                        implicitHeight: 30
                        quiet: true
                        iconName: "up"
                        tip: "Jouer ce passage plus tôt"
                        enabled: side.piece.rank > 0
                        onClicked: side.view.commit(Cuts.shift(side.view.pieces, side.view.current, -1), side.view.current)
                    }
                    PushButton {
                        implicitHeight: 30
                        quiet: true
                        iconName: "down"
                        tip: "Jouer ce passage plus tard"
                        enabled: side.piece.rank < side.view.kept.length - 1
                        onClicked: side.view.commit(Cuts.shift(side.view.pieces, side.view.current, 1), side.view.current)
                    }
                }
            }
            Section {
                title: "Textes"
                CaptionEditor {
                    Layout.fillWidth: true
                    at: side.view.now
                    duration: side.view.duration
                    current: side.view.caption
                    onCurrentChanged: {
                        side.view.caption = current;
                        current = Qt.binding(() => side.view.caption);
                    }
                    onSeekRequested: s => {
                        side.view.transport.pause();
                        side.view.transport.seek(s);
                    }
                }
            }
            Section {
                title: "Cadre"
                RatioPicker {
                    value: side.view.ratio
                    onPicked: v => side.setRatio(v)
                }
                Text {
                    Layout.fillWidth: true
                    text: side.view.ratio === "source" ? "L'image entière est gardée." : side.view.ratio === "free" ? "Glisse le cadre, ou son coin pour l'agrandir." : "Glisse le cadre sur la vidéo pour choisir la zone."
                    color: Theme.muted
                    wrapMode: Text.Wrap
                    font.family: Theme.font
                    font.pixelSize: 13
                }
            }
            Section {
                title: "Son"
                LabeledSlider {
                    visible: !side.view.separateAudio
                    label: "Volume"
                    value: side.view.volume
                    onMoved: v => side.view.volume = v
                }
                LabeledSlider {
                    visible: side.view.separateAudio
                    label: "Jeu"
                    value: side.view.gameVolume
                    onMoved: v => side.view.gameVolume = v
                }
                LabeledSlider {
                    visible: side.view.separateAudio
                    label: "Micro"
                    value: side.view.micVolume
                    onMoved: v => side.view.micVolume = v
                }
                LabeledSlider {
                    visible: side.view.separateVoice
                    label: "Discord"
                    value: side.view.voiceVolume
                    onMoved: v => side.view.voiceVolume = v
                }
                Text {
                    visible: side.view.separateAudio && (side.view.gameVolume !== 1 || side.view.micVolume !== 1 || side.view.voiceVolume !== 1)
                    Layout.fillWidth: true
                    text: "Ce mélange s'entend dans la vidéo exportée."
                    color: Theme.muted
                    wrapMode: Text.Wrap
                    font.family: Theme.font
                    font.pixelSize: 13
                }
                SwitchLine {
                    label: "Égaliser le volume"
                    on: side.view.normalize
                    onSwitched: on => side.view.normalize = on
                }
            }
            Section {
                title: "Image"
                last: !side.view.clip.id
                SwitchLine {
                    label: "Filigrane ClipForge"
                    on: side.view.watermark
                    onSwitched: on => side.view.watermark = on
                }
                Segmented {
                    visible: side.view.watermark
                    Layout.fillWidth: true
                    fill: true
                    color: Theme.canvas
                    rows: [{ value: 0, name: "↖" }, { value: 1, name: "↗" }, { value: 2, name: "↙" }, { value: 3, name: "↘" }]
                    value: side.view.corner
                    onPicked: v => side.view.corner = v
                }
            }
            Section {
                visible: !!side.view.clip.id
                title: "Tags"
                last: true
                TagEditor {
                    clip: side.view.clip
                }
            }
        }
    }
}
