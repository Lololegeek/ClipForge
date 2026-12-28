import QtQuick
import "../../theme"

// Large keyboard key of the demonstrations.
Rectangle {
    id: key
    property string text: ""
    property bool down: false
    width: Math.max(52, label.width + 28)
    height: 52
    radius: 10
    color: down ? Theme.accent : Theme.raised
    border.color: down ? Theme.accent : Theme.edge
    scale: down ? 0.93 : 1
    Behavior on scale {
        NumberAnimation {
            duration: Theme.time(90)
        }
    }
    Label {
        id: label
        anchors.centerIn: parent
        text: key.text
        color: key.down ? "#0c0c0e" : Theme.text
        font.pixelSize: 20
        font.weight: Font.DemiBold
    }
}
