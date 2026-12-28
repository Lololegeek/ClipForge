import QtQuick
import "../../theme"
import "motion.js" as Motion

// Three clips, three keys.
Frame {
    id: scene
    ground: "#08080a"
    readonly property var moves: [
        { at: 0.16, key: 2, side: 1, name: "Garder", ground: "#b80c0c0e", ink: "#f3f3f5", bar: "#73737c" },
        { at: 0.40, key: 0, side: -1, name: "Jeter", ground: "#d13a161a", ink: "#ff7a80", bar: "#8a3f44" },
        { at: 0.64, key: 1, side: 0, name: "Favori", ground: "#d1232342", ink: "#b9b9ff", bar: "#8c8cff" }
    ]
    readonly property int step: moves.filter(m => t >= m.at + 0.12).length
    readonly property var move: moves[step] || null
    Label {
        x: 24
        y: 18
        text: "Trier la partie"
        font.weight: Font.DemiBold
    }
    Label {
        x: 136
        y: 18
        text: Math.min(4, scene.step + 1) + " sur 4"
        color: Theme.muted
    }
    Shot { // the next one waits behind
        x: 190
        y: 58
        width: 580
        height: 326
        shots: scene.shots
        index: scene.step + 1
        ground: "#08080a"
        opacity: scene.move ? 0.35 + 0.65 * Motion.part(scene.t, scene.move.at + 0.05, scene.move.at + 0.12) : 1
        visible: scene.step < 3
    }
    Shot {
        readonly property real go: scene.move ? Motion.clamp((scene.t - scene.move.at - 0.05) / 0.07) : 0
        x: 190 + (scene.move ? scene.move.side : 0) * go * go * 420
        y: 58 - (scene.move && scene.move.side === 0 ? go * go * 120 : 0)
        width: 580
        height: 326
        rotation: (scene.move ? scene.move.side : 0) * go * 7
        opacity: 1 - go
        shots: scene.shots
        index: scene.step
        ground: "#08080a"
        Rectangle {
            anchors.fill: parent
            radius: 8
            visible: !!scene.move && scene.t >= scene.move.at
            color: scene.move ? scene.move.ground : "transparent"
            Label {
                anchors.centerIn: parent
                text: scene.move ? scene.move.name : ""
                color: scene.move ? scene.move.ink : "transparent"
                font.pixelSize: 44
                font.weight: Font.DemiBold
            }
        }
    }
    Row {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 408
        spacing: 44
        Repeater {
            model: [{ key: "←", name: "Jeter" }, { key: "↑", name: "Favori" }, { key: "→", name: "Garder" }]
            Column {
                required property var modelData
                required property int index
                spacing: 8
                KeyCap {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: parent.modelData.key
                    down: scene.moves.some(m => m.key === parent.index && Motion.press(scene.t, m.at - 0.01, 0.06))
                }
                Label {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: parent.modelData.name
                    color: Theme.secondary
                    font.pixelSize: 14
                }
            }
        }
    }
    Row {
        x: 24
        y: 514
        spacing: 6
        Repeater {
            model: 4
            Rectangle {
                required property int index
                width: 223
                height: 5
                radius: 2.5
                color: index < scene.step ? scene.moves[index].bar : index === scene.step ? Theme.text : Theme.raised
            }
        }
    }
}
