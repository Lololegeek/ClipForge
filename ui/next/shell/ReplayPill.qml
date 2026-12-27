import QtQuick
import QtQuick.Controls
import "../../theme"
import "../controls"
import "replay.js" as Replay

// Always visible in the top bar: the state of the replay, and the button that keeps a clip.
Rectangle {
    id: pill
    readonly property bool running: Replay.running(appController.state)
    readonly property real filled: Math.min(appController.metrics.bufferSeconds || 0, total)
    readonly property real total: Math.max(1, appController.config.replaySeconds)
    signal panelRequested(Item from)
    implicitWidth: row.width + 3
    implicitHeight: 36
    radius: Theme.radiusSm
    color: Theme.surface
    Row {
        id: row
        height: parent.height
        AbstractButton {
            id: live
            height: parent.height
            implicitWidth: state.width + 26
            hoverEnabled: true
            Accessible.name: Replay.text(appController.state)
            onClicked: pill.panelRequested(pill)
            HoverHandler {
                cursorShape: Qt.PointingHandCursor
            }
            contentItem: Item {
                Row {
                    id: state
                    anchors.centerIn: parent
                    spacing: 9
                    Ring {
                        anchors.verticalCenter: parent.verticalCenter
                        width: 16
                        height: 16
                        value: pill.running ? pill.filled / pill.total : 0
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: Replay.text(appController.state)
                        color: appController.state === "Error" ? Theme.danger : Theme.text
                        font.family: Theme.font
                        font.pixelSize: 14
                    }
                    Text {
                        visible: pill.running
                        anchors.verticalCenter: parent.verticalCenter
                        text: Theme.duration(pill.filled)
                        color: Theme.muted
                        font.family: Theme.font
                        font.pixelSize: 14
                    }
                }
            }
            background: Rectangle {
                radius: Theme.radiusSm
                color: live.hovered ? Theme.raised : "transparent"
                border.width: live.visualFocus ? 2 : 0
                border.color: Theme.accent
            }
        }
        PushButton {
            anchors.verticalCenter: parent.verticalCenter
            implicitHeight: 30
            primary: true
            text: pill.running ? "Garder" : "Activer"
            shortcut: pill.running ? appController.keyName(appController.config.saveKey) : ""
            enabled: pill.running ? appController.state !== "Saving" : Replay.idle(appController.state)
            onClicked: pill.running ? appController.saveReplay() : appController.start()
        }
    }
}
