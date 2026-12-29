import QtQuick
import "../../theme"
import "../clips"

// Which part of the picture a zoomed passage shows: drag the frame over the picture being shown.
ClipThumb {
    id: pad
    property var piece: ({ zoom: 1, zoomX: 0.5, zoomY: 0.5 })
    property Item video: null // the player's picture, drawn here without its zoom
    readonly property real shape: video && video.sourceRect.height > 0 ? video.sourceRect.width / video.sourceRect.height : 16 / 9
    property real cx: piece.zoomX
    property real cy: piece.zoomY
    signal aimed(real x, real y)
    implicitHeight: width / shape
    ground: Theme.navigation
    radius: 6
    readonly property real side: 1 / Math.max(1, piece.zoom)
    readonly property real boxX: cx * width * (1 - side)
    readonly property real boxY: cy * height * (1 - side)
    function sync() {
        cx = piece.zoomX;
        cy = piece.zoomY;
    }
    onPieceChanged: if (!hand.pressed)
        sync()
    ShaderEffectSource {
        anchors.fill: parent
        sourceItem: pad.visible ? pad.video : null
    }
    Repeater { // dimmed area: above, below, left, right
        model: 4
        Rectangle {
            required property int index
            color: "#a8080809"
            x: index === 3 ? pad.boxX + pad.width * pad.side : 0
            y: index === 0 ? 0 : index === 1 ? pad.boxY + pad.height * pad.side : pad.boxY
            width: index < 2 ? pad.width : index === 2 ? pad.boxX : pad.width - x
            height: index === 0 ? pad.boxY : index === 1 ? pad.height - y : pad.height * pad.side
        }
    }
    Rectangle {
        x: pad.boxX
        y: pad.boxY
        width: pad.width * pad.side
        height: pad.height * pad.side
        color: "transparent"
        border.color: Theme.accent
        border.width: 2
    }
    MouseArea {
        id: hand
        anchors.fill: parent
        cursorShape: Qt.SizeAllCursor
        preventStealing: true
        Accessible.name: "Zone agrandie"
        function aim(mouse) {
            const place = (at, size) => Math.max(0, Math.min(1, (at / size - pad.side / 2) / (1 - pad.side)));
            pad.cx = place(mouse.x, width);
            pad.cy = place(mouse.y, height);
        }
        onPressed: mouse => aim(mouse)
        onPositionChanged: mouse => aim(mouse)
        onReleased: pad.aimed(pad.cx, pad.cy)
        onCanceled: pad.sync()
    }
}
