import QtQuick
import "../../theme"

// The drawing surface of a scene: always 960 × 540, scaled to the room available.
Item {
    id: frame
    property real t: 0
    property var shots: []       // thumbnails of the user's own clips
    property color ground: Theme.canvas
    default property alias content: inside.data
    readonly property real fit: Math.min(width / 960, height / 540)
    Rectangle {
        anchors.centerIn: parent
        width: 960
        height: 540
        scale: frame.fit
        radius: 14
        color: frame.ground
        border.color: Theme.edge
        Item {
            id: inside
            anchors.fill: parent
            anchors.margins: 1
            clip: true
        }
    }
}
