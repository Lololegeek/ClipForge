import QtQuick
import QtQuick.Layouts
import "../../../theme"

// Titled list of crosshairs, as many on a line as the width allows.
ColumnLayout {
    id: grid
    property string title: ""
    property var designs: []
    property string current: ""
    signal used(string id)
    signal edited(var design)
    signal more(var design, Item from)
    Layout.fillWidth: true
    spacing: 12
    Text {
        text: grid.title
        color: Theme.text
        font.family: Theme.font
        font.pixelSize: 17
        font.weight: Font.DemiBold
    }
    Flow {
        id: flow
        Layout.fillWidth: true
        spacing: 10
        readonly property int columns: Math.max(1, Math.floor((width + spacing) / (124 + spacing)))
        readonly property real side: Math.floor((width - (columns - 1) * spacing) / columns)
        Repeater {
            model: grid.designs
            CrosshairCard {
                required property var modelData
                width: Math.min(flow.side, 170)
                height: 144
                design: modelData
                current: modelData.id === grid.current
                onClicked: grid.used(modelData.id)
                onEdited: grid.edited(modelData)
                onMore: from => grid.more(modelData, from)
            }
        }
    }
}
