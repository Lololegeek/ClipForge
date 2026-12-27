import QtQuick
import QtQuick.Controls
import "../../theme"

ToolTip {
    id: tip
    delay: 500
    padding: 8
    leftPadding: 10
    rightPadding: 10
    font.family: Theme.font
    font.pixelSize: 13
    contentItem: Text {
        text: tip.text
        font: tip.font
        color: Theme.text
    }
    background: Rectangle {
        radius: 7
        color: Theme.raised
        border.color: Theme.edge
    }
}
