import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../theme"
import "sharing.js" as Sharing

RowLayout {
    id: picker
    property string value: "source"
    signal picked(string value)
    Layout.fillWidth: true
    spacing: 6
    Repeater {
        model: Sharing.RATIOS
        AbstractButton {
            id: cell
            required property var modelData
            readonly property bool current: picker.value === modelData.value
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            implicitHeight: 66
            hoverEnabled: true
            Accessible.name: modelData.name
            Accessible.checked: current
            onClicked: picker.picked(modelData.value)
            HoverHandler {
                cursorShape: Qt.PointingHandCursor
            }
            contentItem: Item {
                Rectangle {
                    readonly property real side: 24 / Math.max(cell.modelData.w, cell.modelData.h)
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 21 - height / 2
                    width: cell.modelData.w * side
                    height: cell.modelData.h * side
                    radius: 3
                    color: cell.current ? Theme.accentSurface : "transparent"
                    border.width: 1.5
                    border.color: cell.current ? Theme.accent : cell.hovered ? Theme.text : Theme.secondary
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 7
                    text: cell.modelData.name
                    color: cell.current || cell.hovered ? Theme.text : Theme.secondary
                    font.family: Theme.font
                    font.pixelSize: 13
                }
            }
            background: Rectangle {
                radius: Theme.radiusSm
                color: cell.current ? Theme.raised : Theme.canvas
                border.width: cell.visualFocus ? 2 : 0
                border.color: Theme.accent
            }
        }
    }
}
