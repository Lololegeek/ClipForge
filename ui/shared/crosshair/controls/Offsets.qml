import QtQuick
import QtQuick.Layouts
import "../../../theme"
import "../../../next/controls"

// Distance from the middle of the game, in pixels.
RowLayout {
    id: line
    property int across: 0
    property int down: 0
    signal moved(int across, int down)
    spacing: 6
    component Name: Text {
        color: Theme.muted
        font.family: Theme.font
        font.pixelSize: 13
    }
    Name {
        text: "X"
    }
    NumberField {
        value: line.across
        from: -1000
        to: 1000
        Accessible.name: "Décalage vers la droite"
        onEdited: v => line.moved(v, line.down)
    }
    Name {
        Layout.leftMargin: 4
        text: "Y"
    }
    NumberField {
        value: line.down
        from: -1000
        to: 1000
        Accessible.name: "Décalage vers le bas"
        onEdited: v => line.moved(line.across, v)
    }
    PushButton {
        visible: line.across !== 0 || line.down !== 0
        implicitHeight: 28
        quiet: true
        text: "Centrer"
        onClicked: line.moved(0, 0)
    }
}
