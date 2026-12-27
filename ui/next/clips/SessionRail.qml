import QtQuick
import "../../theme"
import "../controls"
import "../controls/format.js" as Format

// Ruler of the time played: one mark per clip, at the moment it was saved.
Item {
    id: rail
    required property var library
    property var session: null
    readonly property real from: session ? new Date(session.start).getTime() : 0
    readonly property real to: session ? new Date(session.end).getTime() : 0
    readonly property real span: to - from
    readonly property var ticks: {
        const step = span > 6 * 3600000 ? 1800000 : span > 1200000 ? 600000 : 60000, out = [];
        if (!visible)
            return out;
        const labelled = step * (span > 1200000 ? 3 : 5), room = 46 / Math.max(1, width) * span;
        const offset = new Date(from).getTimezoneOffset() * 60000;
        for (let t = Math.ceil(from / step) * step; t < to; t += step)
            out.push({ at: t, label: (t - offset) % labelled === 0 && t - from > room && to - t > room });
        return out;
    }
    signal opened(int clipId)
    visible: !!session && session.clips.length > 1 && span > 120000
    implicitHeight: visible ? 42 : 0
    function place(time) {
        return Math.max(0, Math.min(1, (time - from) / Math.max(1, span))) * (width - 4) + 2;
    }
    Rectangle {
        y: 25
        width: parent.width
        height: 1
        color: Theme.line
    }
    Repeater {
        model: rail.ticks
        Item {
            required property var modelData
            x: rail.place(modelData.at)
            Rectangle {
                y: 25 - height
                width: 1
                height: modelData.label ? 12 : 6
                color: modelData.label ? "#73737c" : "#48484f"
            }
            Text {
                visible: modelData.label
                y: 28
                x: -width / 2
                text: Qt.formatTime(new Date(modelData.at), "HH:mm")
                color: Theme.muted
                font.family: Theme.font
                font.pixelSize: 12
            }
        }
    }
    Text {
        y: 28
        text: rail.session ? Format.hour(rail.session.start) : ""
        color: Theme.muted
        font.family: Theme.font
        font.pixelSize: 12
    }
    Text {
        y: 28
        anchors.right: parent.right
        text: rail.session ? Format.hour(rail.session.end) : ""
        color: Theme.muted
        font.family: Theme.font
        font.pixelSize: 12
    }
    Repeater {
        model: rail.visible ? rail.session.clips : []
        Item {
            id: mark
            required property var modelData
            readonly property bool hot: hover.hovered || rail.library.hot === modelData.id
            x: rail.place(new Date(modelData.created).getTime()) - width / 2
            width: 16
            height: 26
            z: hot ? 2 : 1
            Accessible.role: Accessible.Button
            Accessible.name: modelData.name
            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                width: 4
                height: mark.hot ? 25 : 18
                radius: 2
                color: mark.hot ? Theme.text : Theme.accent
                Behavior on height {
                    NumberAnimation {
                        duration: Theme.time(160)
                        easing.type: Easing.OutCubic
                    }
                }
            }
            HoverHandler {
                id: hover
                cursorShape: Qt.PointingHandCursor
                onHoveredChanged: {
                    if (hovered)
                        rail.library.hot = mark.modelData.id;
                    else if (rail.library.hot === mark.modelData.id)
                        rail.library.hot = 0;
                }
            }
            TapHandler {
                onTapped: rail.opened(mark.modelData.id)
            }
            Tip {
                visible: hover.hovered
                delay: 200
                text: mark.modelData.name + ", " + Format.hour(mark.modelData.created)
            }
        }
    }
}
