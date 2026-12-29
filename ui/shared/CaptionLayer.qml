import QtQuick
import ClipForge.Playback 1.0
import "../theme"
import "captions.js" as Captions

// Texts of the montage over the video, drawn as in the export. They can be picked and moved up or down.
Item {
    id: texts
    property real at: 0          // seconds in the source
    property int current: -1
    property bool editable: true
    readonly property var captions: appController.captions
    signal picked(int index)
    Repeater {
        model: texts.captions.length
        CaptionItem {
            id: text
            required property int index
            readonly property var row: texts.captions[index] || ({})
            property real draggedY: -1
            anchors.fill: parent
            visible: texts.at >= row.from && texts.at < row.to
            caption: draggedY < 0 ? row : Object.assign({}, row, { y: draggedY })
            Rectangle {
                visible: texts.editable && (hand.containsMouse || hand.pressed || texts.current === text.index)
                x: text.area.x - 6
                y: text.area.y - 4
                width: text.area.width + 12
                height: text.area.height + 8
                radius: 4
                color: "transparent"
                border.color: Theme.accent
                border.width: texts.current === text.index ? 2 : 1
            }
            MouseArea {
                id: hand
                enabled: texts.editable
                x: text.area.x - 6
                y: text.area.y - 4
                width: text.area.width + 12
                height: text.area.height + 8
                hoverEnabled: true
                preventStealing: true
                cursorShape: Qt.SizeVerCursor
                property real grab: 0
                property real before: 0
                onPressed: mouse => {
                    texts.picked(text.index);
                    grab = mapToItem(texts, 0, mouse.y).y;
                    before = text.row.y;
                }
                onPositionChanged: mouse => {
                    if (!pressed)
                        return;
                    const moved = mapToItem(texts, 0, mouse.y).y - grab;
                    if (text.draggedY >= 0 || Math.abs(moved) > 3)
                        text.draggedY = Math.max(0.05, Math.min(0.95, before + moved / texts.height));
                }
                onReleased: {
                    if (text.draggedY >= 0)
                        appController.setCaptions(Captions.changed(texts.captions, text.index, { y: text.draggedY }));
                    text.draggedY = -1;
                }
                onCanceled: text.draggedY = -1
            }
        }
    }
}
