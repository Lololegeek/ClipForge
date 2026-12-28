import QtQuick
import "../../theme"

// 16:9 picture of a clip with rounded corners. ground: colour behind the thumbnail, painted over the corners.
Item {
    id: thumb
    property string source: ""
    property color ground: Theme.canvas
    property real radius: Theme.radiusSm
    property bool missing: false
    default property alias content: over.data
    clip: true
    Rectangle {
        anchors.fill: parent
        color: "#000000"
    }
    Text {
        anchors.centerIn: parent
        visible: picture.status !== Image.Ready
        text: thumb.missing ? "Fichier manquant" : thumb.source ? "" : "Miniature en préparation"
        color: Theme.muted
        font.family: Theme.font
        font.pixelSize: 12
    }
    Image {
        id: picture
        anchors.fill: parent
        source: thumb.source ? window.fileUrl(thumb.source) : ""
        sourceSize.width: 640
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
    }
    Item {
        id: over
        anchors.fill: parent
    }
    Rectangle {
        anchors.fill: parent
        anchors.margins: -6
        color: "transparent"
        radius: thumb.radius + 6
        border.width: 6
        border.color: thumb.ground
    }
}
