import QtQuick
import QtQuick.Layouts
import "../../../theme"
import "../../../components"

// Label, slider and number of one value.
RowLayout {
    id: line
    property string label: ""
    property int value: 0
    property int from: 0
    property int to: 100
    property string unit: ""
    signal moved(int value)
    Layout.fillWidth: true
    spacing: 8
    Text {
        Layout.preferredWidth: 106
        text: line.label
        color: Theme.secondary
        elide: Text.ElideRight
        font.family: Theme.font
        font.pixelSize: 13
    }
    CSlider {
        Layout.fillWidth: true
        implicitWidth: 60
        implicitHeight: 28
        from: line.from
        to: Math.max(line.to, line.value)
        stepSize: 1
        value: line.value
        Accessible.name: line.label
        onMoved: line.moved(Math.round(value))
    }
    NumberField {
        value: line.value
        from: line.from
        to: Math.max(line.to, line.value)
        unit: line.unit
        Accessible.name: line.label
        onEdited: v => line.moved(v)
    }
}
