import QtQuick
import QtQuick.Layouts
import "../../theme"
import "../controls"
import "../controls/format.js" as Format
import "replay.js" as Replay

// Under the replay button: choose how far back to keep, on a ruler of the last seconds.
Popover {
    id: panel
    readonly property bool running: Replay.running(appController.state)
    readonly property int total: Math.max(5, appController.config.replaySeconds)
    readonly property int filled: Math.floor(Math.min(appController.metrics.bufferSeconds || 0, total))
    property real wanted: 0
    readonly property int keep: Math.max(5, Math.min(total, Math.round(wanted)))
    width: 400
    padding: 18
    onAboutToShow: wanted = appController.config.clipSeconds > 0 ? Math.min(appController.config.clipSeconds, total) : total
    contentItem: ColumnLayout {
        spacing: 14
        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 3
                Text {
                    text: Replay.text(appController.state)
                    color: Theme.text
                    font.family: Theme.font
                    font.pixelSize: 17
                    font.weight: Font.DemiBold
                }
                Text {
                    Layout.fillWidth: true
                    text: panel.running ? (appController.currentGame ? appController.currentGame + ", " : "") + Theme.duration(panel.filled) + " en mémoire" : "Rien n'est gardé tant qu'il est en pause"
                    color: Theme.muted
                    elide: Text.ElideRight
                    font.family: Theme.font
                    font.pixelSize: 13
                }
            }
            Toggle {
                label: "Replay"
                on: panel.running
                enabled: panel.running || Replay.idle(appController.state)
                onSwitched: on => on ? appController.start() : appController.stop()
            }
        }
        // One line per slice of the replay; the kept part is lit, the empty part is dimmed.
        Item {
            id: ruler
            Layout.fillWidth: true
            implicitHeight: 56
            enabled: panel.running
            opacity: enabled ? 1 : 0.4
            activeFocusOnTab: true
            readonly property int lines: 50
            function pick(x) {
                panel.wanted = (1 - Math.max(0, Math.min(1, x / width))) * panel.total;
            }
            Keys.onLeftPressed: panel.wanted = Math.min(panel.total, panel.keep + 1)
            Keys.onRightPressed: panel.wanted = Math.max(5, panel.keep - 1)
            Accessible.role: Accessible.Slider
            Accessible.name: "Durée à garder, " + panel.keep + " secondes"
            Row {
                anchors.bottom: parent.bottom
                spacing: (ruler.width - ruler.lines * 3) / (ruler.lines - 1)
                Repeater {
                    model: ruler.lines
                    Rectangle {
                        required property int index
                        readonly property real ago: (1 - index / (ruler.lines - 1)) * panel.total
                        anchors.bottom: parent.bottom
                        width: 3
                        height: index % 5 ? 22 : 34
                        radius: 1.5
                        color: ago > panel.filled ? Theme.line : ago <= panel.keep ? Theme.accent : "#4a4a52"
                    }
                }
            }
            Rectangle {
                x: (1 - panel.keep / panel.total) * (ruler.width - 3)
                width: 3
                height: parent.height
                radius: 1.5
                color: Theme.text
                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 15
                    height: 15
                    radius: 7.5
                    color: Theme.text
                    border.width: ruler.activeFocus ? 3 : 0
                    border.color: Theme.accent
                }
            }
            HoverHandler {
                cursorShape: Qt.SizeHorCursor
            }
            DragHandler {
                target: null
                yAxis.enabled: false
                onCentroidChanged: if (active)
                    ruler.pick(centroid.position.x)
            }
            TapHandler {
                onPressedChanged: if (pressed)
                    ruler.pick(point.position.x)
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: -8
            Text {
                text: "Il y a " + (panel.total % 60 ? panel.total + " s" : panel.total / 60 + " min")
                color: Theme.muted
                font.family: Theme.font
                font.pixelSize: 13
                Layout.fillWidth: true
            }
            Text {
                text: "Maintenant"
                color: Theme.muted
                font.family: Theme.font
                font.pixelSize: 13
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            PushButton {
                text: "Tout garder"
                shortcut: appController.keyName(appController.config.saveKey | 0x40000)
                enabled: panel.running && appController.state !== "Saving"
                onClicked: {
                    panel.close();
                    appController.saveFull();
                }
            }
            PushButton {
                Layout.fillWidth: true
                primary: true
                enabled: panel.running && appController.state !== "Saving"
                text: "Garder " + (panel.keep >= 60 ? Theme.duration(panel.keep) : panel.keep + " s")
                onClicked: {
                    panel.close();
                    appController.saveSeconds(panel.keep);
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 4
            Text {
                Layout.fillWidth: true
                elide: Text.ElideRight
                text: Theme.sourceLabel(appController.config.mode) + (appController.config.microphone === "disabled" ? ", sans micro" : appController.micMuted ? ", micro coupé" : ", avec micro")
                color: Theme.secondary
                font.family: Theme.font
                font.pixelSize: 13
            }
            PushButton {
                quiet: true
                implicitHeight: 32
                iconName: "gear"
                text: "Régler"
                onClicked: {
                    panel.close();
                    window.page = 5;
                }
            }
        }
    }
}
