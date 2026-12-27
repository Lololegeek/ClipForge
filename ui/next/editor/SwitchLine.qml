import QtQuick
import QtQuick.Layouts
import "../../theme"
import "../controls"

RowLayout {
    id: line
    property string label: ""
    property alias on: toggle.on
    signal switched(bool on)
    Layout.fillWidth: true
    Text {
        Layout.fillWidth: true
        text: line.label
        color: Theme.secondary
        wrapMode: Text.Wrap
        font.family: Theme.font
        font.pixelSize: 14
    }
    Toggle {
        id: toggle
        label: line.label
        onSwitched: on => line.switched(on)
    }
}
