import QtQuick
import QtQuick.Controls
import "../../theme"

// On/off switch. The value stays with its owner: a click only emits switched(on).
AbstractButton {
    id: control
    property bool on: false
    property string label: ""
    signal switched(bool on)
    implicitWidth: 40
    implicitHeight: 24
    hoverEnabled: true
    opacity: enabled ? 1 : 0.45
    Accessible.role: Accessible.CheckBox
    Accessible.name: label
    Accessible.checked: on
    onClicked: switched(!on)
    HoverHandler {
        cursorShape: Qt.PointingHandCursor
    }
    contentItem: Item {}
    background: Rectangle {
        radius: height / 2
        color: control.on ? Theme.text : control.hovered ? "#4a4a52" : "#3a3a40"
        border.width: control.visualFocus ? 2 : 0
        border.color: Theme.accent
        Behavior on color {
            ColorAnimation {
                duration: Theme.time(150)
            }
        }
        Rectangle {
            x: control.on ? parent.width - width - 3 : 3
            anchors.verticalCenter: parent.verticalCenter
            width: 18
            height: 18
            radius: 9
            color: control.on ? Theme.canvas : Theme.text
            Behavior on x {
                NumberAnimation {
                    duration: Theme.time(160)
                    easing.type: Easing.OutCubic
                }
            }
        }
    }
}
