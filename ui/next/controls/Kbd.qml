import QtQuick
import "../../theme"

// A keyboard key next to the action it triggers.
Rectangle {
    property alias text: label.text
    property bool onLight: false
    visible: text.length > 0
    implicitWidth: Math.max(20, label.implicitWidth + 10)
    implicitHeight: 20
    radius: 4
    color: onLight ? "#d3d3d9" : Theme.raised
    Text {
        id: label
        anchors.centerIn: parent
        color: parent.onLight ? "#2b2b30" : Theme.secondary
        font.family: Theme.font
        font.pixelSize: 12
    }
}
