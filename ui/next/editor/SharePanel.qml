import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../theme"
import "../controls"
import "../controls/format.js" as Format
import "sharing.js" as Sharing

// Where the montage goes, in one click: no file dialog, the result lands in the Exports folder.
Popover {
    id: panel
    required property var view
    property string destination: "discord"
    property var custom: ({ height: 1080, fps: 60, codec: "h264" })
    readonly property var target: Sharing.target(destination)
    readonly property string obstacle: Sharing.lossy(view, appController.edit)
    readonly property bool blocked: destination === "lossless" && obstacle.length > 0
    width: 380
    function set(key, value) {
        const next = Object.assign({}, custom);
        next[key] = value;
        custom = next;
    }
    function send(then) {
        const o = Object.assign({ label: target.name }, target.options || Object.assign({ format: "mp4" }, custom));
        o.volume = view.volume;
        o.gameVolume = view.gameVolume;
        o.micVolume = view.micVolume;
        o.voiceVolume = view.voiceVolume;
        o.normalize = view.normalize;
        o.watermark = view.watermark;
        o.watermarkCorner = view.corner;
        close();
        view.transport.pause();
        view.feed.sharing(view.clip.name || "Montage", target.name, view.clip.thumbnail || "");
        appController.shareClip(o, then);
    }
    contentItem: ColumnLayout {
        spacing: 8
        Text {
            Layout.fillWidth: true
            text: Format.clock(panel.view.output) + (panel.view.kept.length > 1 ? " en " + panel.view.kept.length + " passages" : "")
            color: Theme.text
            font.family: Theme.font
            font.pixelSize: 16
            font.weight: Font.DemiBold
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.leftMargin: -8
            Layout.rightMargin: -8
            spacing: 1
            Repeater {
                model: Sharing.TARGETS
                AbstractButton {
                    id: choice
                    required property var modelData
                    readonly property bool current: panel.destination === modelData.id
                    Layout.fillWidth: true
                    implicitHeight: 46
                    hoverEnabled: true
                    opacity: modelData.id === "lossless" && panel.obstacle ? 0.5 : 1
                    Accessible.name: modelData.name
                    Accessible.checked: current
                    onClicked: panel.destination = modelData.id
                    HoverHandler {
                        cursorShape: Qt.PointingHandCursor
                    }
                    contentItem: Item {
                        Column {
                            x: 10
                            anchors.verticalCenter: parent.verticalCenter
                            Text {
                                text: choice.modelData.name
                                color: Theme.text
                                font.family: Theme.font
                                font.pixelSize: 14
                                font.weight: Font.Medium
                            }
                            Text {
                                text: Sharing.info(choice.modelData.id, panel.view.ratio, panel.custom)
                                color: Theme.secondary
                                font.family: Theme.font
                                font.pixelSize: 13
                            }
                        }
                    }
                    background: Rectangle {
                        radius: 9
                        color: choice.current ? Theme.accentSurface : choice.hovered ? Theme.surface : "transparent"
                        border.width: choice.visualFocus ? 2 : 0
                        border.color: Theme.accent
                    }
                }
            }
        }
        ColumnLayout {
            visible: panel.destination === "custom"
            Layout.fillWidth: true
            spacing: 6
            Segmented {
                Layout.fillWidth: true
                fill: true
                color: Theme.surface
                rows: [{ value: 720, name: "720p" }, { value: 1080, name: "1080p" }, { value: 1440, name: "1440p" }, { value: 2160, name: "4K" }, { value: 0, name: "Origine" }]
                value: panel.custom.height
                onPicked: v => panel.set("height", v)
            }
            Segmented {
                Layout.fillWidth: true
                fill: true
                color: Theme.surface
                rows: [{ value: 30, name: "30 i/s" }, { value: 60, name: "60 i/s" }, { value: 120, name: "120 i/s" }]
                value: panel.custom.fps
                onPicked: v => panel.set("fps", v)
            }
            Segmented {
                Layout.fillWidth: true
                fill: true
                color: Theme.surface
                rows: [{ value: "h264", name: "H.264" }, { value: "hevc", name: "HEVC" }]
                value: panel.custom.codec
                onPicked: v => panel.set("codec", v)
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 6
            spacing: 8
            PushButton {
                visible: panel.destination === "discord"
                iconName: "send"
                text: "Envoyer"
                enabled: !appController.exportBusy && !!appController.config.discordWebhook
                tip: appController.config.discordWebhook ? "Dans le salon relié" : ""
                onClicked: panel.send("discord")
            }
            PushButton {
                visible: panel.destination === "discord"
                Layout.fillWidth: true
                primary: true
                text: "Préparer et copier"
                enabled: !appController.exportBusy
                onClicked: panel.send("copy")
            }
            PushButton {
                visible: panel.destination !== "discord"
                Layout.fillWidth: true
                primary: true
                text: panel.destination === "phone" ? "Préparer le QR code" : "Exporter en " + panel.target.ext
                enabled: !appController.exportBusy && !panel.blocked
                onClicked: panel.send(panel.destination === "phone" ? "phone" : "")
            }
        }
        Text {
            Layout.fillWidth: true
            text: appController.exportBusy ? "Un export est en cours, attends qu'il se termine." : panel.blocked ? panel.obstacle : panel.destination === "lossless" ? "Le début peut partir jusqu'à deux secondes plus tôt, sur une image complète." : panel.destination === "phone" ? "Ton téléphone doit être sur le même réseau que ce PC." : panel.destination === "discord" && !appController.config.discordWebhook ? "Pour envoyer directement, relie un salon dans Paramètres, Discord." : "L'original n'est jamais modifié."
            color: Theme.muted
            wrapMode: Text.Wrap
            font.family: Theme.font
            font.pixelSize: 13
        }
    }
}
