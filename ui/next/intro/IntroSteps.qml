import QtQuick
import "../../theme"

// One segment per scene; the current one fills as it plays. A click goes to the scene.
Row {
    id: steps
    property int count: 1
    property int current: 0
    property real progress: 0
    signal picked(int index)
    spacing: 6
    Repeater {
        model: steps.count
        Item {
            id: step
            required property int index
            width: (steps.width - steps.spacing * (steps.count - 1)) / steps.count
            height: 18
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width
                height: hover.hovered ? 6 : 4
                radius: height / 2
                color: Theme.raised
                Rectangle {
                    width: parent.width * (step.index < steps.current ? 1 : step.index === steps.current ? steps.progress : 0)
                    height: parent.height
                    radius: height / 2
                    color: Theme.text
                }
            }
            HoverHandler {
                id: hover
                cursorShape: Qt.PointingHandCursor
            }
            TapHandler {
                onTapped: steps.picked(step.index)
            }
        }
    }
}
