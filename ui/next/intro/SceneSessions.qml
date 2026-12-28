import QtQuick
import "../../theme"
import "motion.js" as Motion

// Loose clips gather into sessions, then the pointer scrubs through one of them.
Frame {
    id: scene
    readonly property real scrub: Motion.glide(t, 0.6, 0.92)
    readonly property bool over: t > 0.57
    MiniBar {}
    Repeater {
        model: [
            { y: 66, text: "Hier soir", sub: "21 h 04 à 22 h 40, 4 clips" },
            { y: 304, text: "Samedi", sub: "15 h 12 à 16 h 05, 4 clips" }
        ]
        Row {
            required property var modelData
            required property int index
            x: 24
            y: modelData.y
            spacing: 10
            opacity: Motion.part(scene.t, 0.26 + index * 0.08, 0.38 + index * 0.08)
            Label {
                text: parent.modelData.text
                font.pixelSize: 19
                font.weight: Font.DemiBold
            }
            Label {
                anchors.baseline: parent.children[0].baseline
                text: parent.modelData.sub
                color: Theme.muted
                font.pixelSize: 14
            }
        }
    }
    Repeater {
        model: 8
        Item {
            id: card
            required property int modelData
            readonly property real own: Motion.glide(scene.t, 0.06 + modelData * 0.02, 0.32 + modelData * 0.02)
            readonly property real fromX: [70, 640, 330, 520, 150, 730, 420, 250][modelData]
            readonly property real fromY: [120, 90, 250, 330, 380, 300, 80, 200][modelData]
            readonly property bool chosen: modelData === 1
            x: Motion.mix(fromX, 24 + (modelData % 4) * 229, own)
            y: Motion.mix(fromY, modelData < 4 ? 104 : 342, own)
            width: 219
            height: 123
            rotation: Motion.mix([-7, 5, 9, -4, 6, -8, 3, -5][modelData], 0, own)
            opacity: Motion.part(scene.t, 0, 0.08)
            z: chosen ? 5 : 0
            scale: chosen && scene.over ? 1 + 0.12 * Motion.part(scene.t, 0.57, 0.62) : 1
            Shot {
                anchors.fill: parent
                shots: scene.shots
                // the picture changes under the pointer, as the real one does
                index: card.chosen && scene.over ? 1 + Math.floor(scene.scrub * 4) : card.modelData
            }
            Rectangle {
                visible: card.chosen && scene.over
                x: 10 + scene.scrub * (parent.width - 30)
                width: 2.5
                height: parent.height
                color: Theme.accent
            }
            Rectangle {
                visible: card.chosen && scene.over
                x: 8
                y: parent.height - 28
                width: 44
                height: 20
                radius: 4
                color: "#d90c0c0e"
                Label {
                    anchors.centerIn: parent
                    font.pixelSize: 12
                    text: "0:" + String(Math.round(scene.scrub * 30)).padStart(2, "0")
                }
            }
        }
    }
    Repeater { // names appear once sorted
        model: 8
        Rectangle {
            required property int modelData
            x: 24 + (modelData % 4) * 229
            y: (modelData < 4 ? 104 : 342) + 136
            width: [130, 96, 150, 110, 120, 144, 88, 126][modelData]
            height: 9
            radius: 4.5
            color: Theme.raised
            opacity: Motion.part(scene.t, 0.4, 0.5)
        }
    }
    Cursor {
        opacity: Motion.part(scene.t, 0.44, 0.48)
        x: scene.t < 0.58 ? Motion.mix(700, 256, Motion.glide(scene.t, 0.44, 0.58)) : 256 + scene.scrub * 200
        y: Motion.mix(470, 176, Motion.glide(scene.t, 0.44, 0.58))
    }
}
