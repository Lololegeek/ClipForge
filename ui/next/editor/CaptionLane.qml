import QtQuick
import "../../theme"

// Texts on the timeline: drag one to move it, or its ends to change how length it stays.
Item {
    id: lane
    required property var view
    property real track: 1
    property var draft: null // texts while one is being dragged
    readonly property var list: draft || appController.captions
    readonly property real scaleX: track / view.duration
    Repeater {
        model: lane.list.length
        Rectangle {
            id: bar
            required property int index
            readonly property var row: lane.list[index] || ({ from: 0, to: 0, text: "" })
            readonly property bool current: lane.view.caption === index
            x: row.from * lane.scaleX
            width: Math.max(6, (row.to - row.from) * lane.scaleX)
            height: lane.height
            radius: 5
            color: current ? Theme.accent : Theme.raised
            clip: true
            Text {
                anchors.fill: parent
                anchors.leftMargin: 8
                anchors.rightMargin: 4
                verticalAlignment: Text.AlignVCenter
                text: bar.row.text.replace(/\n/g, " ")
                elide: Text.ElideRight
                color: bar.current ? Theme.canvas : Theme.text
                font.family: Theme.font
                font.pixelSize: 12
            }
        }
    }
    MouseArea {
        id: hand
        anchors.fill: parent
        hoverEnabled: true
        preventStealing: true
        property int index: -1
        property string side: ""
        property real start: 0
        property var before: null
        readonly property var over: containsMouse && !pressed ? hit(mouseX) : null
        cursorShape: side === "start" || side === "end" || over && (over.side === "start" || over.side === "end") ? Qt.SizeHorCursor : over ? Qt.PointingHandCursor : Qt.ArrowCursor
        function hit(x) {
            const list = appController.captions, order = list.map((c, i) => i).sort((a, b) => (b === lane.view.caption) - (a === lane.view.caption) || b - a);
            for (const i of order) {
                const a = list[i].from * lane.scaleX, b = Math.max(a + 6, list[i].to * lane.scaleX), grip = Math.min(8, (b - a) / 3);
                if (x >= a && x <= b)
                    return { index: i, side: x < a + grip ? "start" : x > b - grip ? "end" : "all" };
            }
            return null;
        }
        onPressed: mouse => {
            const target = hit(mouse.x);
            lane.view.takeKeys();
            if (!target) {
                lane.view.caption = -1;
                return lane.view.transport.seek(mouse.x / lane.scaleX);
            }
            index = target.index;
            side = target.side;
            start = mouse.x;
            before = appController.captions[index];
            lane.view.caption = index;
        }
        onPositionChanged: mouse => {
            if (!pressed || !before || !lane.draft && Math.abs(mouse.x - start) < 3)
                return;
            const moved = (mouse.x - start) / lane.scaleX, end = lane.view.duration, length = before.to - before.from, next = Object.assign({}, before);
            if (side === "start")
                next.from = Math.max(0, Math.min(before.to - 0.2, before.from + moved));
            else if (side === "end")
                next.to = Math.min(end, Math.max(before.from + 0.2, before.to + moved));
            else {
                next.from = Math.max(0, Math.min(end - length, before.from + moved));
                next.to = next.from + length;
            }
            lane.draft = appController.captions.map((c, i) => i === index ? next : c);
        }
        function finish(keep) {
            const next = lane.draft;
            if (keep && next)
                appController.setCaptions(next);
            else if (keep && before)
                lane.view.transport.seek(before.from + 0.02);
            lane.draft = before = null;
            side = "";
        }
        onReleased: finish(true)
        onCanceled: finish(false)
    }
}
