import QtQuick
import QtQuick.Layouts
import "../../theme"
import "../../components"
import "../controls"
import "../controls/format.js" as Format

// Controls over the fullscreen video; they fade out when the pointer rests.
Item {
    id: bar
    required property var view
    property bool shown: true
    onVisibleChanged: if (visible)
        wake()
    function wake() {
        shown = true;
        rest.restart();
    }
    Timer {
        id: rest
        interval: 2200
        onTriggered: bar.shown = !bar.view.playing
    }
    HoverHandler {
        cursorShape: bar.shown ? Qt.ArrowCursor : Qt.BlankCursor
        onPointChanged: if (bar.visible)
            bar.wake()
    }
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 18
        height: 56
        radius: 12
        color: "#e6151517"
        opacity: bar.shown || !bar.view.playing ? 1 : 0
        visible: opacity > 0
        Behavior on opacity {
            NumberAnimation {
                duration: Theme.time(160)
            }
        }
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            spacing: 8
            PushButton {
                quiet: true
                iconName: bar.view.playing ? "pause" : "play"
                tip: "Lire ou pause (Espace)"
                onClicked: bar.view.transport.toggle()
            }
            Text {
                text: Format.clock(bar.view.now)
                color: Theme.text
                font.family: Theme.font
                font.pixelSize: 14
                Layout.preferredWidth: 58
            }
            CSlider {
                Layout.fillWidth: true
                focusPolicy: Qt.NoFocus
                from: 0
                to: bar.view.duration
                value: bar.view.now
                onMoved: bar.view.transport.seek(value)
                KillTicks {
                    anchors.verticalCenter: parent.verticalCenter
                    x: parent.leftPadding + 12
                    width: parent.availableWidth - 24
                    height: 14
                    kills: bar.view.kills
                    duration: bar.view.duration
                }
            }
            PushButton {
                quiet: true
                iconName: bar.view.muted ? "mute" : "sound"
                tip: "Couper le son (M)"
                onClicked: bar.view.muted = !bar.view.muted
            }
            PushButton {
                quiet: true
                iconName: "full"
                tip: "Quitter le plein écran (Échap)"
                onClicked: window.setImmersive(false)
            }
        }
    }
}
