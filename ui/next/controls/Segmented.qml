import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../theme"

// One choice among a few. rows: [{value, name, available?}]. A click only emits picked(value).
Rectangle {
    id: control
    property var rows: []
    property var value
    property bool fill: false
    signal picked(var value)
    implicitWidth: row.implicitWidth + 6
    implicitHeight: 36
    radius: Theme.radiusSm
    color: Theme.navigation
    opacity: enabled ? 1 : 0.45
    RowLayout {
        id: row
        anchors.fill: parent
        anchors.margins: 3
        spacing: 2
        Repeater {
            model: control.rows.length // not the rows: a new list with the same choices keeps the buttons
            delegate: AbstractButton {
                id: cell
                required property int index
                readonly property var modelData: control.rows[index] || ({})
                readonly property bool current: control.value === modelData.value
                Layout.fillHeight: true
                Layout.fillWidth: control.fill
                Layout.preferredWidth: control.fill ? 1 : implicitWidth
                implicitWidth: label.implicitWidth + 24
                enabled: modelData.available !== false
                hoverEnabled: true
                Accessible.name: modelData.name || ""
                Accessible.checked: current
                onClicked: if (!current)
                    control.picked(modelData.value)
                HoverHandler {
                    cursorShape: Qt.PointingHandCursor
                }
                contentItem: Text {
                    id: label
                    text: cell.modelData.name || ""
                    color: !cell.enabled ? "#5c5c65" : cell.current || cell.hovered ? Theme.text : Theme.secondary
                    font.family: Theme.font
                    font.pixelSize: 13
                    font.weight: cell.current ? Font.DemiBold : Font.Normal
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    radius: 6
                    color: cell.current ? Theme.raised : "transparent"
                    border.width: cell.visualFocus ? 2 : 0
                    border.color: Theme.accent
                }
            }
        }
    }
}
