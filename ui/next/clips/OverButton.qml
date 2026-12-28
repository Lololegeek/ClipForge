import QtQuick
import QtQuick.Controls
import "../../theme"
import "../controls"

// Small dark button over a thumbnail: favourite star, or selection box.
AbstractButton {
    id: button
    property bool on: false
    property bool checkbox: false
    property string iconName: ""
    property string label: ""
    implicitWidth: 32
    implicitHeight: 32
    hoverEnabled: true
    Accessible.name: label
    Accessible.checked: on
    HoverHandler {
        cursorShape: Qt.PointingHandCursor
    }
    contentItem: Item {
        Rectangle {
            visible: button.checkbox
            anchors.centerIn: parent
            width: 17
            height: 17
            radius: 4
            color: button.on ? Theme.accent : "transparent"
            border.width: 1.5
            border.color: button.on ? Theme.accent : Theme.text
            Icon {
                visible: button.on
                anchors.centerIn: parent
                name: "check"
                size: 14
                color: Theme.canvas
            }
        }
        Icon {
            visible: !button.checkbox
            anchors.centerIn: parent
            name: button.iconName
            filled: button.on
            color: button.on ? Theme.accent : Theme.text
        }
    }
    background: Rectangle {
        radius: 7
        color: button.hovered ? "#0c0c0e" : "#d10c0c0e"
        border.width: button.visualFocus ? 2 : 0
        border.color: Theme.accent
    }
}
