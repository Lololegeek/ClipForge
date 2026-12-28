import QtQuick
import QtQuick.Layouts
import "../../theme"
import "../../components"

ColumnLayout {
    id: field
    property string label: ""
    property real value: 1
    signal moved(real value)
    Layout.fillWidth: true
    spacing: -2
    RowLayout {
        Layout.fillWidth: true
        Text {
            Layout.fillWidth: true
            text: field.label
            color: Theme.secondary
            font.family: Theme.font
            font.pixelSize: 13
        }
        Text {
            text: Math.round(field.value * 100) + " %"
            color: Theme.secondary
            font.family: Theme.font
            font.pixelSize: 13
        }
    }
    CSlider {
        Layout.fillWidth: true
        Layout.leftMargin: -5
        Layout.rightMargin: -5
        from: 0
        to: 2
        stepSize: 0.05
        value: field.value
        Accessible.name: field.label
        onMoved: field.moved(value)
    }
}
