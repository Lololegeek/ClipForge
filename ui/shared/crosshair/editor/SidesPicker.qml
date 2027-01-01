import QtQuick
import QtQuick.Layouts
import "../../../theme"
import "../../../next/controls"

// Which arms, quarters or sides of the shape are drawn. At least one stays.
RowLayout {
    id: line
    required property var form
    property string label: ""
    signal changed(var values)
    readonly property int count: ["up", "right", "down", "left"].filter(k => form[k]).length
    Layout.fillWidth: true
    spacing: 4
    Text {
        Layout.fillWidth: true
        text: line.label
        color: Theme.secondary
        font.family: Theme.font
        font.pixelSize: 13
    }
    Repeater {
        model: [{ key: "left", icon: "back", name: "Gauche" }, { key: "up", icon: "up", name: "Haut" }, { key: "down", icon: "down", name: "Bas" }, { key: "right", icon: "next", name: "Droite" }]
        PushButton {
            required property var modelData
            readonly property bool on: !!line.form[modelData.key]
            implicitHeight: 30
            quiet: !on
            iconName: modelData.icon
            iconSize: 16
            tone: on ? Theme.accentHover : Theme.muted
            tip: modelData.name
            Accessible.checked: on
            onClicked: if (!on || line.count > 1)
                line.changed({ [modelData.key]: !on })
        }
    }
}
