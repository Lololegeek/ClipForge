import QtQuick
import "../../theme"

// Pictures dropped on the page. Other files are left to the rest of the window, which imports videos.
DropArea {
    id: drop
    signal pictures(var files)
    function isPicture(url) {
        return /\.(png|jpe?g|bmp|gif)$/i.test(url);
    }
    keys: ["text/uri-list"]
    onEntered: drag => drag.accepted = drag.urls.some(u => isPicture(u.toString()))
    onDropped: event => pictures(event.urls.map(u => u.toString()).filter(isPicture))
    Rectangle {
        anchors.fill: parent
        visible: drop.containsDrag
        color: "#e60c0c0e"
        border.width: 2
        border.color: Theme.accent
        Text {
            anchors.centerIn: parent
            text: "Dépose tes viseurs ici"
            color: Theme.text
            font.family: Theme.font
            font.pixelSize: 26
            font.weight: Font.DemiBold
        }
    }
}
