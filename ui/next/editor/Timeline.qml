import QtQuick
import "../../theme"
import "../clips"
import "../controls"
import "../controls/format.js" as Format
import "cuts.js" as Cuts

// Ruler, pictures and sound of the whole source. One pointer handler works out what is under it, so a piece can
// be split or merged in the middle of a gesture without losing the pointer.
Item {
    id: line
    required property var view
    property real zoom: 1
    readonly property real duration: view.duration
    readonly property real track: Math.max(1, (width - 32) * zoom)
    readonly property real filmTop: 28
    readonly property real filmHeight: window.height < 800 ? 48 : 66
    readonly property real waveHeight: window.height < 800 ? 36 : 46
    readonly property real grip: 12
    property var peaks: []
    readonly property real body: filmHeight + waveHeight // pictures and sound
    readonly property bool texts: appController.captions.length > 0
    implicitHeight: filmTop + body + (texts ? 30 : 0)
    function at(seconds) {
        return seconds / duration * track;
    }
    function setZoom(value, pointer) {
        const t = (flick.contentX + pointer - 16) / track;
        zoom = Math.max(1, Math.min(6, value));
        flick.contentX = Math.max(0, Math.min(flick.contentWidth - flick.width, t * track - pointer + 16));
    }
    readonly property string path: view.clip.path || ""
    onPathChanged: peaks = path ? appController.previews.peaks(path) : []
    Connections {
        target: appController.previews
        function onPeaksReady(path, values) {
            if (path === line.path)
                line.peaks = values;
        }
    }
    // Follow the head when zoomed in.
    Connections {
        target: line.view
        enabled: line.zoom > 1 && line.view.playing
        function onNowChanged() {
            const x = line.at(line.view.now) - flick.contentX;
            if (x > flick.width - 60 || x < 0)
                flick.contentX = Math.max(0, Math.min(flick.contentWidth - flick.width, line.at(line.view.now) - 60));
        }
    }
    Flickable {
        id: flick
        anchors.fill: parent
        contentWidth: line.track + 32
        interactive: false
        clip: true
        Item {
            id: inner
            x: 16
            width: line.track
            height: line.height
            // Ruler
            Repeater {
                id: ruler
                readonly property real step: [0.5, 1, 2, 5, 10, 15, 30, 60, 120, 300].find(s => line.at(s) > 74) || 600
                model: Math.min(400, Math.floor(line.duration / step * 5) + 1)
                Rectangle {
                    required property int index
                    readonly property bool main: index % 5 === 0
                    x: line.at(index * ruler.step / 5)
                    y: 24 - height
                    width: 1
                    height: main ? 10 : 5
                    color: main ? "#73737c" : "#48484f"
                    Text {
                        visible: parent.main && parent.x < line.track - 34
                        x: 5
                        anchors.bottom: parent.bottom
                        anchors.bottomMargin: -2
                        text: ruler.step < 1 ? Format.clock(index * ruler.step / 5) : Theme.duration(index * ruler.step / 5)
                        color: Theme.muted
                        font.family: Theme.font
                        font.pixelSize: 12
                    }
                }
            }
            // Pictures
            Rectangle {
                y: line.filmTop
                width: parent.width
                height: line.filmHeight
                color: Theme.surface
            }
            Repeater {
                id: film
                model: Math.max(1, Math.round(line.track / (line.filmHeight * 16 / 9)))
                FilmStrip {
                    required property int index
                    x: index * line.track / film.count
                    y: line.filmTop
                    width: Math.ceil(line.track / film.count)
                    height: line.filmHeight
                    path: line.path
                    duration: line.duration
                    wanted: true
                    position: (index + 0.5) / film.count
                }
            }
            // Sound
            Rectangle {
                y: line.filmTop + line.filmHeight
                width: parent.width
                height: line.waveHeight
                color: "#1c1c2b"
                Repeater {
                    model: line.peaks
                    Rectangle {
                        required property real modelData
                        required property int index
                        readonly property real slot: line.track / 240
                        x: index * slot + slot * 0.2
                        anchors.verticalCenter: parent.verticalCenter
                        width: Math.max(1, slot * 0.55)
                        height: Math.max(1, modelData * (line.waveHeight - 8))
                        color: Theme.accent
                        opacity: 0.75
                    }
                }
            }
            // Pieces
            Repeater {
                model: line.view.pieces.length
                Item {
                    id: box
                    required property int index
                    readonly property var piece: line.view.pieces[index] || ({ a: 0, b: 0, keep: true, speed: 1, rank: 0 })
                    readonly property bool selected: line.view.current === index
                    readonly property color tone: selected ? Theme.accent : "#5b5b75"
                    x: line.at(piece.a)
                    y: line.filmTop
                    width: line.at(piece.b) - x
                    height: line.body
                    Image {
                        visible: !box.piece.keep
                        anchors.fill: parent
                        source: "hatch.svg"
                        fillMode: Image.Tile
                        opacity: 0.88
                    }
                    Rectangle {
                        anchors.fill: parent
                        radius: box.piece.keep ? 7 : 0
                        color: "transparent"
                        border.width: box.piece.keep || box.selected ? 2 : 0
                        border.color: box.piece.keep ? box.tone : Theme.muted
                    }
                    Repeater {
                        model: box.piece.keep ? 2 : 0
                        Rectangle {
                            required property int index
                            x: index ? box.width - width : 0
                            width: Math.min(line.grip, box.width / 2)
                            height: box.height
                            topLeftRadius: index ? 0 : 7
                            bottomLeftRadius: index ? 0 : 7
                            topRightRadius: index ? 7 : 0
                            bottomRightRadius: index ? 7 : 0
                            color: box.tone
                            Rectangle {
                                anchors.centerIn: parent
                                width: 2
                                height: 22
                                radius: 1
                                color: Theme.canvas
                            }
                        }
                    }
                    Rectangle {
                        visible: box.piece.keep && label.text.length > 0 && box.width > 70
                        x: 18
                        y: 7
                        width: label.implicitWidth + 12
                        height: 22
                        radius: 4
                        color: "#d90c0c0e"
                        Text {
                            id: label
                            anchors.centerIn: parent
                            text: [line.view.kept.some((p, i) => i && p.a < line.view.kept[i - 1].a) ? String(box.piece.rank + 1) : "", box.piece.speed !== 1 ? Format.speed(box.piece.speed) : "", box.piece.zoom > 1 ? "zoom " + Format.speed(box.piece.zoom) : ""].filter(t => t).join("   ")
                            color: Theme.text
                            font.family: Theme.font
                            font.pixelSize: 13
                            font.weight: Font.Medium
                        }
                    }
                }
            }
            // Markers
            Repeater {
                model: line.view.markers
                Rectangle {
                    required property real modelData
                    x: line.at(modelData) - 5
                    y: 14
                    width: 10
                    height: 10
                    radius: 2
                    rotation: 45
                    color: Theme.accent
                }
            }
            // Kills
            Repeater {
                model: line.view.kills
                Item {
                    required property real modelData
                    x: line.at(modelData)
                    height: line.filmTop + line.body
                    Rectangle {
                        x: -1
                        y: 22
                        width: 2
                        height: parent.height - 22
                        color: Theme.kill
                        opacity: 0.8
                    }
                    Rectangle {
                        x: -9
                        y: 6
                        width: 18
                        height: 18
                        radius: 9
                        color: Theme.kill
                        Icon {
                            anchors.centerIn: parent
                            name: "target"
                            size: 13
                            color: Theme.canvas
                        }
                    }
                }
            }
            // Playback head
            Item {
                x: line.at(line.view.now)
                height: parent.height
                Rectangle {
                    x: -1
                    y: 12
                    width: 2
                    height: parent.height - 12
                    color: Theme.text
                }
                Rectangle {
                    x: -6
                    y: 6
                    width: 12
                    height: 12
                    radius: 3
                    color: Theme.text
                }
            }
            Rectangle { // time of the edge being moved
                visible: hand.side !== ""
                readonly property real time: hand.side === "start" ? line.view.piece.a : line.view.piece.b
                x: Math.max(0, Math.min(line.track - width, line.at(time) - width / 2))
                width: edgeTime.implicitWidth + 14
                height: 22
                radius: 5
                color: Theme.text
                Text {
                    id: edgeTime
                    anchors.centerIn: parent
                    text: Format.clock(parent.time)
                    color: Theme.canvas
                    font.family: Theme.font
                    font.pixelSize: 13
                    font.weight: Font.Medium
                }
            }
            MouseArea {
                id: hand
                anchors.fill: parent
                anchors.leftMargin: -16
                anchors.rightMargin: -16
                hoverEnabled: true
                preventStealing: true
                property string side: ""
                property var before: []
                property int from: 0
                property real grab: 0
                readonly property var over: containsMouse && !pressed ? hit(mouseX - 16, mouseY) : null
                cursorShape: side || over && over.side ? Qt.SizeHorCursor : over && over.marker !== undefined ? Qt.PointingHandCursor : Qt.ArrowCursor
                function hit(x, y) {
                    const v = line.view;
                    if (y < line.filmTop) {
                        const m = v.moments.find(m => Math.abs(line.at(m) - x) < 9);
                        return m !== undefined && y > 5 ? { marker: m } : {};
                    }
                    // The selected piece first: its edges stay reachable next to a neighbour.
                    const order = v.pieces.map((p, i) => i).sort((a, b) => (b === v.current) - (a === v.current));
                    for (const i of order) {
                        const p = v.pieces[i], a = line.at(p.a), b = line.at(p.b), g = Math.min(line.grip, (b - a) / 2);
                        if (!p.keep)
                            continue;
                        if (x >= a - 3 && x <= a + g)
                            return { index: i, side: "start" };
                        if (x >= b - g && x <= b + 3)
                            return { index: i, side: "end" };
                    }
                    return { index: Cuts.indexAt(v.pieces, x / line.track * line.duration) };
                }
                function snap(t) {
                    const near = 7 / line.track * line.duration;
                    const m = line.view.moments.find(m => Math.abs(m - t) < near);
                    return m === undefined ? t : m;
                }
                onPressed: mouse => {
                    const x = mouse.x - 16, t = x / line.track * line.duration, target = hit(x, mouse.y), v = line.view;
                    v.takeKeys();
                    v.transport.pause();
                    if (target.marker !== undefined)
                        return v.transport.seek(target.marker);
                    if (target.index >= 0)
                        v.current = target.index;
                    if (target.side) {
                        before = v.pieces;
                        from = target.index;
                        grab = t - (target.side === "start" ? v.piece.a : v.piece.b);
                        side = target.side;
                        v.dragging = true;
                    } else {
                        v.transport.seek(t);
                    }
                }
                onPositionChanged: mouse => {
                    if (!pressed)
                        return;
                    const t = (mouse.x - 16) / line.track * line.duration, v = line.view;
                    if (!side)
                        return v.transport.seek(t);
                    const moved = Cuts.moveEdge(before, from, side, snap(t - grab));
                    v.pieces = moved.pieces;
                    v.current = moved.index;
                    v.transport.seek(side === "start" ? v.piece.a : v.piece.b - 0.04);
                }
                function finish() {
                    if (!side)
                        return;
                    const v = line.view, changed = JSON.stringify(v.pieces) !== JSON.stringify(before);
                    side = "";
                    v.dragging = false;
                    if (changed)
                        v.commit(v.pieces, v.current);
                }
                onReleased: finish()
                onCanceled: finish()
                onWheel: wheel => {
                    if (wheel.modifiers & Qt.ControlModifier)
                        line.setZoom(line.zoom * (wheel.angleDelta.y > 0 ? 1.15 : 1 / 1.15), wheel.x - flick.contentX);
                    else
                        flick.contentX = Math.max(0, Math.min(flick.contentWidth - flick.width, flick.contentX - (wheel.angleDelta.x || wheel.angleDelta.y)));
                }
            }
            CaptionLane {
                visible: line.texts
                y: line.filmTop + line.body + 6
                width: parent.width
                height: 24
                view: line.view
                track: line.track
            }
        }
    }
}
