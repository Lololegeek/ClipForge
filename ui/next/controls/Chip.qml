import QtQuick
import QtQuick.Controls
import "../../theme"

// Filter chip: label, optional count and icon, white when active.
AbstractButton {
    id: chip
    property bool active: false
    property int count: -1
    property string iconName: ""
    property string endIcon: ""
    readonly property color ink: active ? Theme.primaryText : hovered ? Theme.text : Theme.secondary
    implicitHeight: 34
    implicitWidth: row.implicitWidth + 24
    hoverEnabled: true
    font.family: Theme.font
    font.pixelSize: 14
    font.weight: active ? Font.DemiBold : Font.Normal
    Accessible.name: text
    Accessible.checked: active
    HoverHandler {
        cursorShape: Qt.PointingHandCursor
    }
    contentItem: Item {
        Row {
            id: row
            anchors.centerIn: parent
            spacing: 7
            Icon {
                visible: chip.iconName.length > 0
                anchors.verticalCenter: parent.verticalCenter
                name: chip.iconName
                size: 15
                color: chip.ink
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: chip.text
                font: chip.font
                color: chip.ink
            }
            Text {
                visible: chip.count >= 0
                anchors.verticalCenter: parent.verticalCenter
                text: chip.count
                font.family: Theme.font
                font.pixelSize: 13
                color: chip.ink
                opacity: 0.75
            }
            Icon {
                visible: chip.endIcon.length > 0
                anchors.verticalCenter: parent.verticalCenter
                name: chip.endIcon
                size: 14
                color: chip.ink
            }
        }
    }
    background: Rectangle {
        radius: 17
        color: chip.active ? Theme.text : chip.hovered ? Theme.navigation : "transparent"
        border.width: chip.visualFocus ? 2 : 0
        border.color: Theme.accent
    }
}
