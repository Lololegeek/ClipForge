import QtQuick
import QtQuick.Layouts
import "../../theme"
import "../../components"
import "../controls"
import "../controls/format.js" as Format
import "cuts.js" as Cuts

// Transport and cutting tools above the timeline.
Rectangle {
    id: deck
    required property var view
    readonly property bool compact: width < 1120
    readonly property bool lastOne: view.piece.keep && view.kept.length === 1
    implicitHeight: 52 + timeline.implicitHeight + 12
    color: Theme.navigation
    Rectangle {
        width: parent.width
        height: 1
        color: Theme.line
    }
    RowLayout {
        id: tools
        x: 14
        width: parent.width - 28
        height: 52
        spacing: 4
        PushButton {
            iconName: deck.view.playing ? "pause" : "play"
            tip: "Lire ou pause (Espace)"
            onClicked: deck.view.transport.toggle()
        }
        Text {
            Layout.leftMargin: 10
            Layout.preferredWidth: 50
            text: Format.clock(Cuts.toOutput(deck.view.pieces, deck.view.now))
            color: Theme.text
            font.family: Theme.font
            font.pixelSize: 16
            font.weight: Font.DemiBold
            font.features: { "tnum": 1 }
        }
        Text {
            Layout.rightMargin: 8
            text: "/ " + Format.clock(deck.view.output) + (Math.abs(deck.view.output - deck.view.duration) > 0.05 && !deck.compact ? "   au lieu de " + Format.clock(deck.view.duration) : "")
            color: Theme.muted
            font.family: Theme.font
            font.pixelSize: 14
        }
        PushButton {
            quiet: true
            iconName: deck.view.muted ? "mute" : "sound"
            tip: deck.view.muted ? "Remettre le son (M)" : "Couper le son (M)"
            onClicked: deck.view.muted = !deck.view.muted
        }
        CSlider {
            implicitWidth: 84
            from: 0
            to: 1
            value: deck.view.muted ? 0 : deck.view.listening
            Accessible.name: "Volume de lecture"
            onMoved: {
                deck.view.muted = false;
                deck.view.listening = value;
            }
        }
        Item {
            Layout.fillWidth: true
        }
        PushButton {
            quiet: true
            iconName: "cut"
            text: "Couper"
            tip: "Couper à la tête de lecture (S)"
            enabled: !deck.view.foreign
            onClicked: deck.view.split()
        }
        PushButton {
            quiet: true
            iconName: deck.view.piece.keep ? "trash" : "undo"
            text: deck.view.piece.keep ? "Retirer" : "Remettre"
            tip: deck.lastOne ? "Coupe d'abord le clip pour en retirer un passage" : deck.view.piece.keep ? "Retirer ce passage (Suppr)" : "Remettre ce passage (Suppr)"
            enabled: !deck.view.foreign && !deck.lastOne
            onClicked: deck.view.toggleKeep()
        }
        PushButton {
            quiet: true
            iconName: "slow"
            text: "Ralenti"
            tone: deck.view.focused ? Theme.accent : Theme.text
            tip: deck.view.focused ? "Enlever le ralenti et le zoom (Z)" : deck.view.focusAt !== deck.view.now ? "Ralentir et zoomer sur ce kill (Z)" : "Ralentir et zoomer ici (Z)"
            enabled: !deck.view.foreign && (deck.view.focused || deck.view.piece.keep)
            onClicked: deck.view.toggleFocus()
        }
        PushButton {
            quiet: true
            iconName: "flag"
            text: "Repère"
            tip: "Poser ou enlever un repère (R)"
            enabled: !!deck.view.clip.id
            onClicked: deck.view.toggleMarker()
        }
        PushButton {
            quiet: true
            iconName: "undo"
            tip: "Annuler (Ctrl+Z)"
            enabled: appController.canUndo
            onClicked: appController.undo()
        }
        PushButton {
            quiet: true
            iconName: "redo"
            tip: "Rétablir (Ctrl+Y)"
            enabled: appController.canRedo
            onClicked: appController.redo()
        }
        CSlider {
            implicitWidth: 96
            from: 1
            to: 6
            value: timeline.zoom
            Accessible.name: "Zoom de la timeline"
            onMoved: timeline.setZoom(value, timeline.width / 2)
            Tip {
                visible: parent.hovered && !parent.pressed
                text: "Zoom (Ctrl + molette)"
            }
        }
        PushButton {
            quiet: true
            iconName: "full"
            tip: "Plein écran (F)"
            onClicked: window.setImmersive(true)
        }
    }
    Timeline {
        id: timeline
        y: 52
        width: parent.width
        view: deck.view
    }
}
