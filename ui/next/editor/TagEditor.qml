import QtQuick
import QtQuick.Layouts
import "../../theme"
import "../../components"
import "../controls"

ColumnLayout {
    id: editor
    required property var clip
    readonly property var tags: String(clip.tags || "").split(",").map(t => t.trim()).filter(t => t)
    Layout.fillWidth: true
    spacing: 9
    function save(list) {
        clipLibrary.tags(clip.id, list.join(", "));
    }
    Flow {
        visible: editor.tags.length > 0
        Layout.fillWidth: true
        spacing: 6
        Repeater {
            model: editor.tags
            PushButton {
                id: tag
                required property string modelData
                implicitHeight: 28
                implicitWidth: label.width + 38
                Accessible.name: "Retirer le tag " + modelData
                onClicked: editor.save(editor.tags.filter(t => t !== modelData))
                contentItem: Item {
                    Text {
                        id: label
                        x: 11
                        anchors.verticalCenter: parent.verticalCenter
                        text: tag.modelData
                        color: Theme.text
                        font.family: Theme.font
                        font.pixelSize: 13
                    }
                    Icon {
                        anchors.right: parent.right
                        anchors.rightMargin: 8
                        anchors.verticalCenter: parent.verticalCenter
                        name: "close"
                        size: 13
                        color: tag.hovered ? Theme.text : Theme.muted
                    }
                }
                background: Rectangle {
                    radius: 14
                    color: tag.hovered ? Theme.edge : Theme.raised
                }
            }
        }
    }
    CField {
        Layout.fillWidth: true
        implicitHeight: 36
        placeholderText: "Ajouter un tag, puis Entrée"
        onAccepted: {
            const next = text.replace(/,/g, " ").trim();
            if (next && editor.tags.indexOf(next) < 0)
                editor.save(editor.tags.concat([next]));
            text = "";
        }
    }
}
