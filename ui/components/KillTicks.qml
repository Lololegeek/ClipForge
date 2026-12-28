import QtQuick
import "../theme"

// The player's kills as red ticks over a playback bar as wide as this item.
Item {
    id: ticks
    property var kills: []
    property real duration: 1
    property real thickness: 4
    Repeater {
        model: ticks.kills
        Rectangle {
            required property real modelData
            x: modelData / Math.max(0.1, ticks.duration) * ticks.width - width / 2
            width: ticks.thickness
            height: ticks.height
            radius: width / 2
            color: Theme.kill
        }
    }
}
