import QtQuick
import "../../theme"
import "../controls"
import "motion.js" as Motion

// The way to the switch, in the interface people have now: Paramètres, then the card at the top.
Frame {
    id: scene
    readonly property bool inSettings: t > 0.26
    readonly property bool on: t > 0.6
    readonly property real k: Motion.glide(t, 0.7, 0.86)
    ground: "#101119"
    Rectangle {
        width: 196
        height: 538
        color: "#171822"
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
                    readonly property bool current: index === (scene.inSettings ? 5 : 0)
                    width: 172
                    height: 38
                    radius: 8
                    color: current ? "#30304c" : "transparent"
                    Label {
                        x: 14
                        anchors.verticalCenter: parent.verticalCenter
                        text: parent.modelData
                        color: parent.current ? "#f0f1fa" : "#b0b3c8"
                        font.pixelSize: 14
                    }
                }
            }
        }
    }
    Item { // Accueil
        x: 222
        visible: !scene.inSettings
        Label {
            y: 24
            text: "Accueil"
            font.pixelSize: 24
            font.weight: Font.DemiBold
        }
        Repeater {
            model: 6
            Shot {
                required property int modelData
                x: (modelData % 3) * 240
                y: 78 + Math.floor(modelData / 3) * 156
                width: 224
                height: 126
                shots: scene.shots
                index: modelData
                ground: "#101119"
            }
        }
    }
    Item { // Paramètres
        x: 222
        visible: scene.inSettings
        opacity: Motion.part(scene.t, 0.26, 0.32)
        Label {
            y: 24
            text: "Paramètres"
            font.pixelSize: 24
            font.weight: Font.DemiBold
        }
        Rectangle {
            y: 80
            width: 690
            height: 104
            radius: 12
            color: "#20222f"
            border.width: 2
            border.color: scene.t > 0.34 ? "#8c8cff" : "#36394d"
            Label {
                x: 22
                y: 26
                text: "Nouvelle interface"
                font.pixelSize: 18
                font.weight: Font.DemiBold
            }
            Label {
                x: 22
                y: 56
                text: "Plus rapide au clavier, plus de place pour les clips."
                color: "#b0b3c8"
                font.pixelSize: 14
            }
            Toggle {
                enabled: false
                opacity: 1
                scale: 1.35
                anchors.right: parent.right
                anchors.rightMargin: 30
                anchors.verticalCenter: parent.verticalCenter
                on: scene.on
            }
        }
        Repeater {
            model: [[210, 90], [268, 690], [322, 690], [376, 690], [446, 130], [500, 690]]
            Rectangle {
                required property var modelData
                y: modelData[0]
                width: modelData[1]
                height: modelData[1] < 200 ? 14 : 40
                radius: 8
                color: "#1a1c27"
            }
        }
    }
    Item { // the new interface wipes over the old one
        anchors.fill: parent
        clip: true
        visible: scene.k > 0
        opacity: scene.k
        transform: Translate {
            y: (1 - scene.k) * 26
        }
        Rectangle {
            anchors.fill: parent
            color: Theme.canvas
        }
        MiniBar {}
        Repeater {
            model: 9
            Shot {
                required property int modelData
                readonly property var place: modelData === 0 ? [24, 100, 370, 208] : modelData < 5 ? [404 + ((modelData - 1) % 2) * 270, 100 + Math.floor((modelData - 1) / 2) * 106, 260, 102] : [24 + (modelData - 5) * 228, 364, 218, 123]
                x: place[0]
                y: place[1]
                width: place[2]
                height: place[3]
                shots: scene.shots
                index: modelData
            }
        }
        Label {
            x: 24
            y: 66
            text: "Hier soir"
            font.pixelSize: 18
            font.weight: Font.DemiBold
        }
        Label {
            x: 24
            y: 330
            text: "Samedi"
            font.pixelSize: 18
            font.weight: Font.DemiBold
        }
    }
    Cursor {
        opacity: 1 - Motion.part(scene.t, 0.68, 0.74)
        readonly property real one: Motion.glide(scene.t, 0.04, 0.22)
        readonly property real two: Motion.glide(scene.t, 0.38, 0.57)
        x: Motion.mix(Motion.mix(620, 96, one), 876, two)
        y: Motion.mix(Motion.mix(420, 302, one), 133, two)
        click: scene.t < 0.4 ? Motion.clamp((scene.t - 0.24) / 0.08) : Motion.clamp((scene.t - 0.585) / 0.08)
    }
}
