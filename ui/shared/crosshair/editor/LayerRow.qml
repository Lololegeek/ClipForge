import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import ClipForge.Playback
import "../../../theme"
import "../../../next/controls"
import "../shapes.js" as Shapes

// One shape of the crosshair. Its actions show when it is selected.
AbstractButton {
    id: row
    required property var form
    property bool current: false
    property bool first: false  // nothing above it
    property bool last: false   // nothing below it
    property bool alone: false
    property bool full: false   // no room for another shape
    signal moved(int step)
    signal duplicated
    signal removed
    implicitHeight: 40
    hoverEnabled: true
    text: Shapes.shapeOf(form.shape).name
    Accessible.checked: current
    HoverHandler {
        cursorShape: Qt.PointingHandCursor
    }
    background: Rectangle {
        radius: Theme.radiusSm
        color: row.current ? Theme.raised : row.hovered ? Theme.surface : "transparent"
        border.width: row.visualFocus ? 2 : 0
        border.color: Theme.accent
    }
    component Act: PushButton {
        implicitHeight: 28
        iconSize: 15
        quiet: true
    }
    contentItem: RowLayout {
        spacing: 2
        CrosshairItem {
            Layout.leftMargin: 6
            Layout.rightMargin: 8
            Layout.preferredWidth: 28
            Layout.preferredHeight: 28
            // Centred here, wherever it is on the crosshair.
            design: ({ layers: [Object.assign({}, row.form, { x: 0, y: 0 })] })
            zoom: 0
        }
        Text {
            Layout.fillWidth: true
            text: row.text
            color: row.current ? Theme.text : Theme.secondary
            elide: Text.ElideRight
            font.family: Theme.font
            font.pixelSize: 14
        }
        Act {
            visible: row.current && !row.alone
            iconName: "up"
            tip: "Passer devant"
            enabled: !row.first
            onClicked: row.moved(1)
        }
        Act {
            visible: row.current && !row.alone
            iconName: "down"
            tip: "Passer derrière"
            enabled: !row.last
            onClicked: row.moved(-1)
        }
        Act {
            visible: row.current
            iconName: "copy"
            tip: "Dupliquer"
            enabled: !row.full
            onClicked: row.duplicated()
        }
        Act {
            visible: row.current && !row.alone
            iconName: "trash"
            tip: "Supprimer"
            onClicked: row.removed()
        }
    }
}
