import QtQuick
import "../../theme"
import "sharing.js" as Sharing

// Crop frame over the video, in fractions of the picture. Saved in the project when a gesture ends.
Item {
    id: cropper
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
            cropper.sync();
        }
    }
    Repeater { // dimmed area: above, below, left, right
        model: 4
        Rectangle {
            required property int index
            color: "#b8080809"
            x: index === 3 ? cropper.boxX + cropper.boxWidth : 0
            y: index === 0 ? 0 : index === 1 ? cropper.boxY + cropper.boxHeight : cropper.boxY
            width: index < 2 ? cropper.width : index === 2 ? cropper.boxX : cropper.width - x
            height: index === 0 ? cropper.boxY : index === 1 ? cropper.height - y : cropper.boxHeight
        }
    }
    Rectangle {
        x: cropper.boxX
        y: cropper.boxY
        width: cropper.boxWidth
        height: cropper.boxHeight
        color: "transparent"
        border.width: 2
        border.color: Theme.accent
        DragHandler {
            id: move
            target: null
            cursorShape: Qt.SizeAllCursor
            onActiveChanged: cropper.began(active)
            onTranslationChanged: if (active) {
                cropper.cx = Math.max(0, Math.min(1 - cropper.cw, cropper.start[0] + translation.x / cropper.width));
                cropper.cy = Math.max(0, Math.min(1 - cropper.ch, cropper.start[1] + translation.y / cropper.height));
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
                onActiveChanged: cropper.began(active)
                onTranslationChanged: if (active) {
                    let w = Math.max(0.12, Math.min(1 - cropper.cx, cropper.start[2] + translation.x / cropper.width));
                    let h = Math.max(0.12, Math.min(1 - cropper.cy, cropper.start[3] + translation.y / cropper.height));
                    if (cropper.wanted > 0) {
                        w = Math.min(w, (1 - cropper.cy) * cropper.wanted / cropper.shape);
                        h = w * cropper.shape / cropper.wanted;
                    }
                    cropper.cw = w;
                    cropper.ch = h;
                }
            }
        }
    }
}
