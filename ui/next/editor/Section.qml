import QtQuick
import QtQuick.Layouts
import "../../theme"

// Titled block of the inspector.
ColumnLayout {
    id: section
    property string title: ""
    property string detail: ""
    property bool last: false
    default property alias content: body.data
    Layout.fillWidth: true
    spacing: 9
    RowLayout {
        Layout.fillWidth: true
        Layout.topMargin: 14
        Text {
            Layout.fillWidth: true
            text: section.title
            color: Theme.text
            font.family: Theme.font
            font.pixelSize: 14
            font.weight: Font.DemiBold
        }
        Text {
            text: section.detail
            color: Theme.muted
            font.family: Theme.font
            font.pixelSize: 13
        }
    }
    ColumnLayout {
        id: body
        Layout.fillWidth: true
        spacing: 9
    }
    Rectangle {
        visible: !section.last
        Layout.fillWidth: true
        Layout.topMargin: 7
        height: 1
        color: Theme.line
    }
}
