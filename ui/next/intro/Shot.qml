import QtQuick
import "../../theme"
import "../clips"

// A clip picture in a scene: one of the user's thumbnails, or a plain tile when the library is empty.
Item {
    id: shot
    property var shots: []
    property int index: 0
    property color ground: Theme.canvas
    property real radius: 8
    readonly property string source: shots.length ? shots[index % shots.length] : ""
    Rectangle {
        visible: !shot.source
        anchors.fill: parent
        radius: shot.radius
        color: ["#33333a", "#2b2b32", "#3b3b43", "#2f2f37", "#383840"][shot.index % 5]
        Rectangle {
            anchors.centerIn: parent
            width: parent.height * 0.34
            height: width
            radius: width / 2
            color: "#4a4a53"
        }
    }
    Loader {
        active: !!shot.source
        anchors.fill: parent
        sourceComponent: ClipThumb {
            source: shot.source
            ground: shot.ground
            radius: shot.radius
        }
    }
}
