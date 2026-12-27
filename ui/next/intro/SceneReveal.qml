import QtQuick
import "../../theme"
import "motion.js" as Motion

// The interface people know turns into the new one: the side menu folds, the clips take the room.
Frame {
    id: scene
    readonly property real k: Motion.glide(t, 0.24, 0.52)
    readonly property real side: Motion.mix(196, 0, k)
    ground: Qt.rgba(Motion.mix(16, 12, k) / 255, Motion.mix(17, 12, k) / 255, Motion.mix(25, 14, k) / 255, 1)
    Rectangle { // old side menu
        x: scene.side - 196
        width: 196
        height: 538
        color: "#171822"
        opacity: 1 - scene.k
        Row {
            x: 20
            y: 22
            spacing: 10
            Image {
                source: "qrc:/assets/icons/clipforge-mark.svg"
                sourceSize.width: 24
                sourceSize.height: 24
            }
            Label {
                text: "ClipForge"
                font.weight: Font.DemiBold
            }
        }
        Column {
            x: 12
            y: 72
            spacing: 4
            Repeater {
                model: ["Accueil", "Mes clips", "Capture", "Éditeur", "Jeux", "Paramètres"]
                Rectangle {
                    required property string modelData
                    required property int index
                    width: 172
                    height: 38
                    radius: 8
                    color: index === 1 ? "#30304c" : "transparent"
                    Label {
                        x: 14
                        anchors.verticalCenter: parent.verticalCenter
                        text: parent.modelData
                        color: parent.index === 1 ? "#f0f1fa" : "#b0b3c8"
                        font.pixelSize: 14
                    }
                }
            }
        }
    }
    Label {
        x: scene.side + 26
        y: 24
        text: "Mes clips"
        font.pixelSize: 24
        font.weight: Font.DemiBold
        opacity: 1 - Motion.part(scene.t, 0.24, 0.34)
    }
    MiniBar {
        y: Motion.mix(-48, 0, Motion.part(scene.t, 0.36, 0.54))
    }
    Repeater {
        model: [
            { y: 66, text: "Hier soir", sub: "21 h 04 à 22 h 40, 5 clips" },
            { y: 330, text: "Samedi", sub: "15 h 12 à 16 h 05, 4 clips" }
        ]
        Row {
            required property var modelData
            x: 24
            y: modelData.y
            spacing: 10
            opacity: Motion.part(scene.t, 0.5, 0.62)
            Label {
                text: parent.modelData.text
                font.pixelSize: 18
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
        model: 9
        Shot {
            required property int modelData
            readonly property real own: Motion.glide(scene.t, 0.26 + modelData * 0.012, 0.56 + modelData * 0.012)
            // before: a regular grid of cards; after: the last clip large, the others around it, then the next session
            readonly property var before: [220 + (modelData % 3) * 240, 78 + Math.floor(modelData / 3) * 156, 224, 126]
            readonly property var after: modelData === 0 ? [24, 100, 370, 208] : modelData < 5 ? [404 + ((modelData - 1) % 2) * 270, 100 + Math.floor((modelData - 1) / 2) * 106, 260, 102] : [24 + (modelData - 5) * 228, 364, 218, 123]
            x: Motion.mix(before[0], after[0], own)
            y: Motion.mix(before[1], after[1], own)
            width: Motion.mix(before[2], after[2], own)
            height: Motion.mix(before[3], after[3], own)
            shots: scene.shots
            index: modelData
            ground: scene.ground
        }
    }
}
