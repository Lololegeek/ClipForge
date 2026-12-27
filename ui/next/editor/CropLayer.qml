import QtQuick
import "../../theme"
import "sharing.js" as Sharing

// Crop frame over the video, in fractions of the picture. Saved in the project when a gesture ends.
Item {
    id: layer
    property string ratio: "source"
    property real shape: 16 / 9
    property real cx: 0
    property real cy: 0
    property real cw: 1
    property real ch: 1
    readonly property bool active: move.active || resize.active
    readonly property real boxX: cx * width
    readonly property real boxY: cy * height
    readonly property real boxWidth: cw * width
    readonly property real boxHeight: ch * height
    readonly property real wanted: (Sharing.RATIOS.find(r => r.value === ratio) || Sharing.RATIOS[0]).r
    property var start: [0, 0, 1, 1]

    function sync() {
        if (active)
            return;
        const c = appController.edit.crop || [0, 0, 1, 1];
        cx = c[0];
        cy = c[1];
        cw = c[2];
        ch = c[3];
    }
    function commit() {
        appController.setCrop(cx, cy, cw, ch);
    }
    function began(on) {
        if (on)
            start = [cx, cy, cw, ch];
        else
            commit();
    }
    Component.onCompleted: sync()
    Connections {
        target: appController
        function onEditChanged() {
            layer.sync();
        }
    }
    Repeater { // dimmed area: above, below, left, right
        model: 4
        Rectangle {
            required property int index
            color: "#b8080809"
            x: index === 3 ? layer.boxX + layer.boxWidth : 0
            y: index === 0 ? 0 : index === 1 ? layer.boxY + layer.boxHeight : layer.boxY
            width: index < 2 ? layer.width : index === 2 ? layer.boxX : layer.width - x
            height: index === 0 ? layer.boxY : index === 1 ? layer.height - y : layer.boxHeight
        }
    }
    Rectangle {
        x: layer.boxX
        y: layer.boxY
        width: layer.boxWidth
        height: layer.boxHeight
        color: "transparent"
        border.width: 2
        border.color: Theme.accent
        DragHandler {
            id: move
            target: null
            cursorShape: Qt.SizeAllCursor
            onActiveChanged: layer.began(active)
            onTranslationChanged: if (active) {
                layer.cx = Math.max(0, Math.min(1 - layer.cw, layer.start[0] + translation.x / layer.width));
                layer.cy = Math.max(0, Math.min(1 - layer.ch, layer.start[1] + translation.y / layer.height));
            }
        }
        Item {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            width: 30
            height: 30
            Rectangle {
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                width: 24
                height: 4
                color: Theme.text
            }
            Rectangle {
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                width: 4
                height: 24
                color: Theme.text
            }
            DragHandler {
                id: resize
                target: null
                cursorShape: Qt.SizeFDiagCursor
                onActiveChanged: layer.began(active)
                onTranslationChanged: if (active) {
                    let w = Math.max(0.12, Math.min(1 - layer.cx, layer.start[2] + translation.x / layer.width));
                    let h = Math.max(0.12, Math.min(1 - layer.cy, layer.start[3] + translation.y / layer.height));
                    if (layer.wanted > 0) {
                        w = Math.min(w, (1 - layer.cy) * layer.wanted / layer.shape);
                        h = w * layer.shape / layer.wanted;
                    }
                    layer.cw = w;
                    layer.ch = h;
                }
            }
        }
    }
}
