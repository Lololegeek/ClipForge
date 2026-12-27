import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../theme"
import "../controls"
import "../controls/format.js" as Format

// What the quick sort is about to do, before anything happens.
Item {
    id: recap
    required property var triage
    readonly property int stay: triage.clips.length - triage.gone.length
    readonly property real freed: triage.gone.reduce((n, c) => n + c.size, 0)
    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(1100, parent.width - 44)
        height: Math.min(implicitHeight, parent.height)
        spacing: 26
        Text {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: (recap.stay ? Format.plural(recap.stay, "clip gardé", "clips gardés") : "Aucun clip gardé") + (recap.freed ? ", " + Theme.size(recap.freed) + " à libérer" : "")
            color: Theme.text
            font.family: Theme.font
            font.pixelSize: 34
            font.weight: Font.DemiBold
        }
        Flickable {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: contentHeight
            contentHeight: wall.height
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}
            Flow {
                id: wall
                spacing: 12
                readonly property int perLine: Math.max(1, Math.min(recap.triage.clips.length, Math.floor((parent.width + 12) / 202)))
                width: perLine * 202 - 12
                x: (parent.width - width) / 2
                Repeater {
                    model: recap.triage.clips
                    Column {
                        id: item
                        required property var modelData
                        required property int index
                        readonly property string choice: recap.triage.choices[index] || "keep"
                        width: 190
                        spacing: 7
                        ClipThumb {
                            width: 190
                            height: 107
                            source: item.modelData.thumbnail || ""
                            ground: "#08080a"
                            opacity: item.choice === "trash" ? 0.3 : 1
                        }
                        Row {
                            spacing: 7
                            Icon {
                                name: recap.triage.kinds[item.choice].icon
                                size: 16
                                color: item.choice === "trash" ? Theme.danger : item.choice === "fav" ? Theme.accent : Theme.secondary
                            }
                            Text {
                                width: 165
                                text: item.modelData.name
                                color: item.choice === "trash" ? Theme.danger : Theme.secondary
                                elide: Text.ElideRight
                                font.family: Theme.font
                                font.pixelSize: 13
                            }
                        }
                    }
                }
            }
        }
        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 8
            PushButton {
                iconName: "undo"
                text: "Revenir au dernier"
                focusPolicy: Qt.NoFocus
                onClicked: recap.triage.undo()
            }
            PushButton {
                primary: true
                text: recap.triage.gone.length ? "Valider et mettre " + recap.triage.gone.length + " à la corbeille" : "Valider"
                shortcut: "Entrée"
                focusPolicy: Qt.NoFocus
                onClicked: recap.triage.apply()
            }
        }
    }
}
