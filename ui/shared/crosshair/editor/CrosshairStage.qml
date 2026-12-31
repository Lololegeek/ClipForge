import QtQuick
import QtQuick.Layouts
import ClipForge.Playback
import "../../../theme"
import "../../../next/controls"

// The crosshair, enlarged, over a background. The selected shape is moved with the mouse or the arrows.
FocusScope {
    id: stage
    required property var draft
    property int zoom: 4
    property string ground: "game"
    function nudge(x, y) {
        const l = draft.layer, keep = v => Math.max(-200, Math.min(200, v));
        if (l)
            draft.edit({ x: keep(l.x + x), y: keep(l.y + y) });
    }
    activeFocusOnTab: true
    Keys.onPressed: event => {
        const step = event.modifiers & Qt.ShiftModifier ? 10 : 1;
        const move = { [Qt.Key_Left]: [-step, 0], [Qt.Key_Right]: [step, 0], [Qt.Key_Up]: [0, -step], [Qt.Key_Down]: [0, step] }[event.key];
        if (!move)
            return;
        event.accepted = true;
        nudge(move[0], move[1]);
    }
    Rectangle {
        anchors.fill: parent
        radius: 12
        color: Theme.navigation
        border.width: stage.activeFocus ? 2 : 0
        border.color: Theme.accent
    }
    Item {
        id: view
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: tools.top
        anchors.margins: 10
        clip: true
        Backdrop {
            anchors.fill: parent
            kind: stage.ground
        }
        CrosshairItem {
            anchors.fill: parent
            design: stage.draft.design
            zoom: stage.zoom
        }
        MouseArea {
            id: hand
            anchors.fill: parent
            property point from
            property var start: null
            cursorShape: pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor
            onPressed: mouse => {
                stage.forceActiveFocus();
                from = Qt.point(mouse.x, mouse.y);
                start = stage.draft.layer;
            }
            onPositionChanged: mouse => {
                if (!start)
                    return;
                const l = stage.draft.layer;
                stage.nudge(start.x + Math.round((mouse.x - from.x) / stage.zoom) - l.x, start.y + Math.round((mouse.y - from.y) / stage.zoom) - l.y);
            }
            onWheel: wheel => stage.zoom = Math.max(1, Math.min(8, wheel.angleDelta.y > 0 ? stage.zoom * 2 : stage.zoom / 2))
        }
        Rectangle { // as in the game, when the big one is enlarged
            visible: stage.zoom > 1
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 10
            width: 116
            height: 116
            radius: 8
            color: Theme.navigation
            Backdrop {
                anchors.fill: parent
                anchors.margins: 2
                kind: stage.ground
                CrosshairItem {
                    anchors.fill: parent
                    design: stage.draft.design
                }
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: parent.bottom
                anchors.topMargin: 5
                text: "Taille réelle"
                color: stage.ground === "dark" ? Theme.secondary : "#1c1c20"
                font.family: Theme.font
                font.pixelSize: 12
            }
        }
    }
    GridLayout {
        id: tools
        columns: stage.width < 430 ? 1 : 2
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 10
        Segmented {
            rows: [{ value: "game", name: "Jeu" }, { value: "dark", name: "Sombre" }, { value: "light", name: "Clair" }]
            value: stage.ground
            onPicked: v => stage.ground = v
        }
        Segmented {
            Layout.alignment: stage.width < 430 ? Qt.AlignLeft : Qt.AlignRight
            rows: [1, 2, 4, 8].map(v => ({ value: v, name: "×" + v }))
            value: stage.zoom
            onPicked: v => stage.zoom = v
        }
    }
}
