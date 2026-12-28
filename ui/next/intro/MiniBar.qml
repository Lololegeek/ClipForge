import QtQuick
import "../../theme"
import "../controls"

// The new top bar, in small.
Item {
    id: bar
    property string current: "Clips"
    width: 958
    height: 48
    Row {
        x: 16
        anchors.verticalCenter: parent.verticalCenter
        spacing: 6
        Image {
            anchors.verticalCenter: parent.verticalCenter
            source: "qrc:/assets/icons/clipforge-mark.svg"
            sourceSize.width: 22
            sourceSize.height: 22
        }
        Item {
            width: 6
            height: 1
        }
        Repeater {
            model: ["Clips", "Jeux", "Paramètres"]
            Rectangle {
                required property string modelData
                readonly property bool on: bar.current === modelData
                width: name.width + 24
                height: 32
                radius: 8
                color: on ? Theme.surface : "transparent"
                Label {
                    id: name
                    anchors.centerIn: parent
                    text: parent.modelData
                    font.pixelSize: 14
                    color: parent.on ? Theme.text : Theme.secondary
                }
            }
        }
    }
    Rectangle {
        anchors.right: parent.right
        anchors.rightMargin: 16
        anchors.verticalCenter: parent.verticalCenter
        width: 196
        height: 32
        radius: 8
        color: Theme.surface
        Rectangle {
            x: 11
            anchors.verticalCenter: parent.verticalCenter
            width: 13
            height: 13
            radius: 6.5
            color: "transparent"
            border.width: 2.5
            border.color: Theme.accent
        }
        Label {
            x: 32
            anchors.verticalCenter: parent.verticalCenter
            font.pixelSize: 13
            text: "Replay actif"
        }
        Rectangle {
            anchors.right: parent.right
            anchors.rightMargin: 3
            anchors.verticalCenter: parent.verticalCenter
            width: 68
            height: 26
            radius: 6
            color: Theme.text
            Label {
                anchors.centerIn: parent
                font.pixelSize: 13
                text: "Garder"
                color: Theme.canvas
            }
        }
    }
}
