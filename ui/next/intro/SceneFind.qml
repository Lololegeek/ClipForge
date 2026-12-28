import QtQuick
import "../../theme"
import "../controls"
import "motion.js" as Motion

// Ctrl K, a few letters, Enter: the montage is ready to paste.
Frame {
    id: scene
    readonly property string typed: "discord".slice(0, Math.floor(Motion.clamp((t - 0.3) / 0.22) * 7))
    readonly property bool open: t > 0.2 && t < 0.74
    MiniBar {}
    Repeater {
        model: 8
        Shot {
            required property int modelData
            x: 24 + (modelData % 4) * 229
            y: 76 + Math.floor(modelData / 4) * 170
            width: 219
            height: 123
            shots: scene.shots
            index: modelData
        }
    }
    Rectangle {
        anchors.fill: parent
        color: "#060608"
        opacity: scene.t > 0.74 ? 0.7 * (1 - Motion.part(scene.t, 0.74, 0.8)) : 0.7 * Motion.part(scene.t, 0.02, 0.1)
    }
    Row {
        anchors.horizontalCenter: parent.horizontalCenter
        y: Motion.mix(230, 452, Motion.glide(scene.t, 0.2, 0.3))
        spacing: 12
        opacity: scene.t < 0.74 ? Motion.part(scene.t, 0.04, 0.12) : 1 - Motion.part(scene.t, 0.74, 0.78)
        KeyCap {
            text: "Ctrl"
            down: scene.t > 0.13 && scene.t < 0.22
        }
        KeyCap {
            text: "K"
            down: scene.t > 0.15 && scene.t < 0.22
        }
        KeyCap {
            visible: scene.t > 0.6
            text: "Entrée"
            down: scene.t > 0.69
        }
    }
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 84
        width: 560
        height: 62 + results.height + 14
        radius: 14
        color: Theme.navigation
        border.color: Theme.edge
        opacity: scene.open ? Motion.part(scene.t, 0.2, 0.26) : 0
        scale: 0.97 + 0.03 * Motion.part(scene.t, 0.2, 0.28)
        Icon {
            x: 20
            y: 21
            name: "search"
            size: 20
        }
        Label {
            x: 54
            y: 17
            text: scene.typed || "Clip, action ou réglage"
            color: scene.typed ? Theme.text : Theme.muted
            font.pixelSize: 19
        }
        Rectangle {
            y: 61
            width: parent.width
            height: 1
            color: Theme.line
        }
        Column {
            id: results
            x: 8
            y: 69
            width: parent.width - 16
            Repeater {
                model: scene.typed.length < 2 ? [{ icon: "check", name: "Garder le clip" }, { icon: "list", name: "Trier la dernière partie" }, { icon: "star", name: "Voir les favoris" }, { icon: "folder", name: "Ouvrir le dossier des clips" }] : [{ icon: "gear", name: "Webhook du salon", sub: "Discord" }, { icon: "gear", name: "Envoyer chaque nouveau clip", sub: "Discord" }, { icon: "gear", name: "Afficher le jeu que je clippe sur mon profil", sub: "Discord" }]
                Rectangle {
                    id: result
                    required property var modelData
                    required property int index
                    width: results.width
                    height: 52
                    radius: 8
                    color: index === 0 ? Theme.raised : "transparent"
                    Icon {
                        x: 14
                        anchors.verticalCenter: parent.verticalCenter
                        name: result.modelData.icon
                        color: Theme.secondary
                    }
                    Label {
                        x: 48
                        anchors.verticalCenter: parent.verticalCenter
                        text: result.modelData.name
                    }
                    Label {
                        anchors.right: parent.right
                        anchors.rightMargin: 16
                        anchors.verticalCenter: parent.verticalCenter
                        text: result.modelData.sub || ""
                        color: Theme.muted
                        font.pixelSize: 13
                    }
                }
            }
        }
    }
    Rectangle { // where Enter leads: the setting itself, pointed at
        anchors.horizontalCenter: parent.horizontalCenter
        y: 210
        width: 640
        height: 96
        radius: 14
        color: Theme.navigation
        border.color: Theme.edge
        opacity: Motion.part(scene.t, 0.76, 0.84)
        scale: 0.96 + 0.04 * Motion.part(scene.t, 0.76, 0.86)
        Rectangle {
            anchors.fill: parent
            anchors.margins: 10
            radius: 8
            color: Theme.accentSurface
            opacity: Motion.part(scene.t, 0.82, 0.88)
        }
        Column {
            x: 28
            anchors.verticalCenter: parent.verticalCenter
            spacing: 3
            Label {
                text: "Webhook du salon"
                font.weight: Font.DemiBold
            }
            Label {
                text: "Paramètres, Discord"
                color: Theme.secondary
                font.pixelSize: 13
            }
        }
        Rectangle {
            anchors.right: parent.right
            anchors.rightMargin: 28
            anchors.verticalCenter: parent.verticalCenter
            width: 270
            height: 38
            radius: 8
            color: Theme.canvas
            Label {
                x: 12
                anchors.verticalCenter: parent.verticalCenter
                text: "https://discord.com/…"
                color: Theme.muted
                font.pixelSize: 14
            }
        }
    }
}
