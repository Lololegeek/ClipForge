import QtQuick
import "../theme"
import "../next/controls"

// Number of kills of a clip, over its picture. Hidden when there is none.
Rectangle {
    id: badge
    property int count: 0
    visible: count > 0
    width: row.implicitWidth + 14
    height: 24
    radius: 5
    color: "#d10c0c0e"
    Accessible.role: Accessible.StaticText
    Accessible.name: count + (count > 1 ? " kills" : " kill")
    Row {
        id: row
        anchors.centerIn: parent
        spacing: 5
        Icon {
            anchors.verticalCenter: parent.verticalCenter
            name: "target"
            size: 14
            color: Theme.kill
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: badge.count
            color: Theme.text
            font.family: Theme.font
            font.pixelSize: 13
            font.weight: Font.Medium
        }
    }
}
