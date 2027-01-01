import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../../theme"
import "../../../next/controls"

// Label and colour; a click opens the picker under it.
RowLayout {
    id: line
    property string label: ""
    property color value: "white"
    signal picked(string color)
    Layout.fillWidth: true
    spacing: 8
    Text {
        Layout.fillWidth: true
        text: line.label
        color: Theme.secondary
        font.family: Theme.font
        font.pixelSize: 13
    }
    AbstractButton {
        id: button
        implicitWidth: 106
        implicitHeight: 30
        hoverEnabled: true
        Accessible.name: line.label
        onClicked: picker.toggleFrom(button)
        HoverHandler {
            cursorShape: Qt.PointingHandCursor
        }
        contentItem: Row {
            leftPadding: 7
            spacing: 8
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: 18
                height: 18
                radius: 5
                color: line.value
                border.color: Theme.line
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: String(line.value).toUpperCase()
                color: Theme.text
                font.family: Theme.mono
                font.pixelSize: 13
            }
        }
        background: Rectangle {
            radius: 6
            color: button.hovered ? Theme.raised : Theme.surface
            border.width: button.visualFocus ? 2 : 0
            border.color: Theme.accent
        }
    }
    Popover {
        id: picker
        ColorPicker {
            value: line.value
            onPicked: color => line.picked(color)
        }
    }
}
