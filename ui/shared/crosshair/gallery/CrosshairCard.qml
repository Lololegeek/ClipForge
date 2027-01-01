import QtQuick
import QtQuick.Controls
import ClipForge.Playback
import "../../../theme"
import "../../../next/controls"

// One crosshair of the gallery. A click uses it.
AbstractButton {
    id: card
    required property var design
    property bool current: false
    signal edited
    signal more(Item from)
    implicitWidth: 132
    implicitHeight: 144
    hoverEnabled: true
    text: design.name
    Accessible.checked: current
    HoverHandler {
        id: over
        cursorShape: Qt.PointingHandCursor
    }
    onDoubleClicked: edited()
    background: Rectangle {
        radius: 12
        color: card.current ? Theme.accentSurface : card.hovered ? Theme.surface : Theme.navigation
        border.width: card.current || card.visualFocus ? 2 : 0
        border.color: Theme.accent
    }
    contentItem: Item {
        CrosshairItem {
            anchors.fill: parent
            anchors.margins: 6
            anchors.bottomMargin: 32
            design: card.design
            zoom: 0
        }
        Text {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 10
            horizontalAlignment: Text.AlignHCenter
            text: card.text
            elide: Text.ElideRight
            color: card.current || card.hovered ? Theme.text : Theme.secondary
            font.family: Theme.font
            font.pixelSize: 13
        }
        PushButton {
            id: menu
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 4
            visible: over.hovered || activeFocus
            implicitHeight: 28
            quiet: true
            iconName: "more"
            tip: "Actions"
            onClicked: card.more(menu)
        }
    }
}
