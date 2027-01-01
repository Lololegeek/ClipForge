import QtQuick
import QtQuick.Layouts
import "../../../theme"
import "../../../components"
import "../../../next/controls"
import "../controls"

// The crosshair of one game and its place there.
Rectangle {
    id: line
    required property var rule // row of crosshairs.games
    readonly property bool warned: rule.caution.length > 0 // off there until a crosshair is chosen by name
    readonly property var rows: (warned ? [] : [{ value: "", name: "Le viseur habituel" }]).concat([{ value: "none", name: "Aucun" }], crosshairs.mine.concat(crosshairs.presets).map(d => ({ value: d.id, name: d.name })))
    readonly property string value: warned && !rule.design ? "none" : rule.design
    function change(values) {
        crosshairs.setGame(rule.executable, Object.assign({ name: rule.name, design: rule.design, x: rule.x, y: rule.y }, values));
    }
    implicitHeight: column.implicitHeight + 20
    radius: Theme.radiusSm
    color: Theme.surface
    ColumnLayout {
        id: column
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 10
        spacing: 8
        RowLayout {
            Layout.fillWidth: true
            Text {
                Layout.fillWidth: true
                text: line.rule.name || line.rule.executable
                color: Theme.text
                elide: Text.ElideRight
                font.family: Theme.font
                font.pixelSize: 14
                font.weight: Font.Medium
            }
            PushButton {
                implicitHeight: 26
                quiet: true
                iconName: "close"
                iconSize: 14
                tip: "Retirer"
                onClicked: crosshairs.removeGame(line.rule.executable)
            }
        }
        Text {
            Layout.fillWidth: true
            visible: line.warned
            text: line.rule.caution
            color: Theme.danger
            wrapMode: Text.Wrap
            font.family: Theme.font
            font.pixelSize: 13
        }
        CCombo {
            Layout.fillWidth: true
            visible: !line.rule.forbidden
            implicitHeight: 34
            textRole: "name"
            model: line.rows
            currentIndex: Math.max(0, line.rows.findIndex(r => r.value === line.value))
            onActivated: index => line.change({ design: line.rows[index].value })
        }
        Offsets {
            visible: !line.rule.forbidden && line.value !== "none"
            across: line.rule.x
            down: line.rule.y
            onMoved: (across, down) => line.change({ x: across, y: down })
        }
    }
}
