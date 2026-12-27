import QtQuick
import "../../theme"
import "../controls"
import "motion.js" as Motion

// Two cuts, one passage removed: it stays hatched on the timeline.
Frame {
    id: scene
    readonly property real head: t < 0.5 ? Motion.mix(0.06, 0.62, Motion.glide(t, 0.06, 0.5)) : Motion.mix(0.62, 0.46, Motion.glide(t, 0.54, 0.64))
    readonly property real first: 0.34
    readonly property real second: 0.62
    readonly property bool cutOne: t > 0.28
    readonly property bool cutTwo: t > 0.52
    readonly property real removed: Motion.part(t, 0.7, 0.76)
    Shot {
        x: 262
        y: 20
        width: 436
        height: 245
        shots: scene.shots
        index: Math.floor(scene.head * 7)
    }
    Rectangle {
        y: 282
        width: 958
        height: 256
        color: Theme.navigation
    }
    Label {
        x: 24
        y: 300
        text: "0:" + String(Math.round(scene.head * 30)).padStart(2, "0")
        font.pixelSize: 17
        font.weight: Font.DemiBold
    }
    Label {
        x: 70
        y: 302
        text: "/ 0:" + Math.round(30 - 30 * (scene.second - scene.first) * scene.removed) + (scene.removed > 0.5 ? "   au lieu de 0:30" : "")
        color: Theme.muted
    }
    Row {
        anchors.right: parent.right
        anchors.rightMargin: 24
        y: 294
        spacing: 18
        Repeater {
            model: [{ icon: "cut", name: "Couper", key: "S", at: [0.27, 0.51] }, { icon: "trash", name: "Retirer", key: "Suppr", at: [0.69] }]
            Rectangle {
                id: tool
                required property var modelData
                readonly property bool down: modelData.at.some(a => Motion.press(scene.t, a, 0.06))
                width: tools.width + 24
                height: 36
                radius: 8
                color: down ? Theme.accentSurface : Theme.surface
                Row {
                    id: tools
                    anchors.centerIn: parent
                    spacing: 9
                    Icon {
                        anchors.verticalCenter: parent.verticalCenter
                        name: tool.modelData.icon
                        color: Theme.text
                    }
                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        text: tool.modelData.name
                    }
                    Kbd {
                        anchors.verticalCenter: parent.verticalCenter
                        text: tool.modelData.key
                    }
                }
            }
        }
    }
    Item {
        id: line
        x: 24
        y: 356
        width: 910
        height: 150
        Row {
            Repeater {
                model: 6
                Shot {
                    required property int modelData
                    width: line.width / 6
                    height: 88
                    radius: 0
                    shots: scene.shots
                    index: modelData
                }
            }
        }
        Rectangle {
            y: 88
            width: parent.width
            height: 62
            color: "#1c1c2b"
            Repeater {
                model: 90
                Rectangle {
                    required property int index
                    x: index * line.width / 90 + 3
                    anchors.verticalCenter: parent.verticalCenter
                    width: 4
                    height: 6 + 44 * Math.abs(Math.sin(index * 0.71) * Math.cos(index * 0.19))
                    radius: 2
                    color: Theme.accent
                    opacity: 0.75
                }
            }
        }
        Repeater {
            model: scene.cutTwo ? 3 : scene.cutOne ? 2 : 1
            Item {
                required property int index
                readonly property var edges: scene.cutTwo ? [0, scene.first, scene.second, 1] : scene.cutOne ? [0, scene.first, 1] : [0, 1]
                readonly property bool middle: scene.cutTwo && index === 1
                x: edges[index] * line.width + (index ? 2 : 0)
                width: edges[index + 1] * line.width - x
                height: line.height
                Image {
                    anchors.fill: parent
                    visible: parent.middle
                    opacity: scene.removed * 0.92
                    source: "../editor/hatch.svg"
                    fillMode: Image.Tile
                }
                Rectangle {
                    anchors.fill: parent
                    radius: 7
                    color: "transparent"
                    border.width: 3
                    border.color: parent.middle && scene.removed > 0.5 ? "transparent" : parent.middle || !scene.cutOne ? Theme.accent : "#5b5b75"
                }
            }
        }
        Rectangle {
            x: scene.head * line.width - 1
            y: -14
            width: 3
            height: line.height + 14
            color: Theme.text
            Rectangle {
                x: -6
                width: 15
                height: 13
                radius: 3
                color: Theme.text
            }
        }
    }
}
