import QtQuick
import QtQuick.Layouts
import "../../theme"
import "../clips"
import "../controls"

Rectangle {
    id: toast
    property var entry: ({})
    signal dismissed(bool byUser)
    readonly property int life: entry.life === undefined ? (entry.error ? 7000 : 4500) : entry.life
    readonly property string image: typeof entry.image === "function" ? entry.image() : entry.image || ""
    implicitHeight: row.implicitHeight + 22
    radius: 12
    color: Theme.surface
    border.color: Theme.edge
    Accessible.role: Accessible.AlertMessage
    Accessible.name: (entry.title || "") + ". " + (entry.sub || "")
    HoverHandler {
        id: hover
    }
    Timer {
        interval: toast.life
        running: toast.life > 0 && !hover.hovered
        onTriggered: toast.dismissed(true)
    }
    RowLayout {
        id: row
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        anchors.leftMargin: toast.image ? 10 : 15
        anchors.rightMargin: 8
        spacing: 12
        ClipThumb {
            visible: toast.image.length > 0
            Layout.preferredWidth: 72
            Layout.preferredHeight: 41
            source: toast.image
            ground: toast.color
            radius: 5
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2
            Text {
                Layout.fillWidth: true
                text: toast.entry.title || ""
                color: toast.entry.error ? Theme.danger : Theme.text
                wrapMode: Text.Wrap
                maximumLineCount: 4
                elide: Text.ElideRight
                font.family: Theme.font
                font.pixelSize: 14
                font.weight: Font.Medium
            }
            Text {
                Layout.fillWidth: true
                visible: text.length > 0
                text: toast.entry.sub || ""
                color: Theme.secondary
                wrapMode: Text.Wrap
                maximumLineCount: 3
                elide: Text.ElideRight
                font.family: Theme.font
                font.pixelSize: 13
            }
            Rectangle {
                visible: !!toast.entry.progress
                Layout.fillWidth: true
                Layout.topMargin: 5
                height: 4
                radius: 2
                color: Theme.raised
                Rectangle {
                    width: parent.width * (toast.entry.progress ? Math.max(0, Math.min(1, toast.entry.progress())) : 0)
                    height: parent.height
                    radius: 2
                    color: Theme.accent
                }
            }
        }
        Repeater {
            model: toast.entry.actions || []
            PushButton {
                required property var modelData
                implicitHeight: 32
                text: modelData.name
                onClicked: {
                    const run = modelData.run;
                    toast.dismissed(false);
                    run();
                }
            }
        }
        PushButton {
            visible: !toast.entry.progress
            implicitHeight: 32
            quiet: true
            iconName: "close"
            iconSize: 16
            tone: Theme.muted
            Accessible.name: "Fermer"
            onClicked: toast.dismissed(true)
        }
    }
}
