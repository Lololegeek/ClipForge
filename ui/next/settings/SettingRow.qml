import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../theme"
import "../../components"
import "../controls"

// Label and help on the left, the right control for the type of setting on the right.
Item {
    id: line
    required property var row
    required property var page
    readonly property var config: page.draft.values
    readonly property var value: page.valueOf(row)
    readonly property string help: {
        const live = {
            version: () => "ClipForge " + appController.version,
            killStatus: () => "Sépare-les par une virgule. " + appController.killStatus,
            killGames: () => appController.killGames.map(g => g.title + (g.needsName ? " *" : "")).join(", ") + ".\n* Ton pseudo est nécessaire. Le mode streamer du jeu doit être désactivé. Dota 2 demande l'option de lancement -gamestateintegration."
        }[row.help];
        const h = live ? live() : row.help;
        return typeof h === "function" ? h(config) || "" : h || "";
    }
    implicitHeight: Math.max(60, content.implicitHeight + 22)
    function flash() {
        glow.restart();
    }
    Rectangle {
        id: highlight
        anchors.fill: parent
        anchors.leftMargin: -12
        anchors.rightMargin: -12
        radius: Theme.radiusSm
        color: Theme.accentSurface
        opacity: 0
        SequentialAnimation {
            id: glow
            NumberAnimation { target: highlight; property: "opacity"; to: 1; duration: Theme.time(160) }
            PauseAnimation { duration: 1100 }
            NumberAnimation { target: highlight; property: "opacity"; to: 0; duration: Theme.time(500) }
        }
    }
    Rectangle {
        width: parent.width
        height: 1
        color: Theme.line
    }
    RowLayout {
        id: content
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        spacing: 24
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2
            Text {
                Layout.fillWidth: true
                text: line.row.label
                color: Theme.text
                wrapMode: Text.Wrap
                font.family: Theme.font
                font.pixelSize: 14
                font.weight: Font.Medium
            }
            Text {
                Layout.fillWidth: true
                visible: text.length > 0
                text: line.help
                color: Theme.muted
                wrapMode: line.row.key === "clips" ? Text.WrapAnywhere : Text.Wrap
                font.family: Theme.font
                font.pixelSize: 13
            }
        }
        Loader {
            enabled: !line.row.enabled || line.row.enabled(line.config)
            sourceComponent: ({ "seg": segmented, "select": choice, "range": range, "switch": toggle, "key": hotkey, "text": field, "action": buttons })[line.row.type]
        }
    }
    Component {
        id: segmented
        Segmented {
            rows: line.page.optionsOf(line.row)
            value: line.value
            onPicked: v => line.page.change(line.row, v)
        }
    }
    Component {
        id: choice
        CCombo {
            implicitWidth: 260
            implicitHeight: 36
            textRole: "name"
            readonly property var rows: line.page.optionsOf(line.row)
            model: rows
            currentIndex: Math.max(count ? 0 : -1, rows.findIndex(r => r.value === line.value))
            onActivated: index => {
                line.page.change(line.row, rows[index].value);
                currentIndex = Qt.binding(() => Math.max(count ? 0 : -1, rows.findIndex(r => r.value === line.value)));
            }
        }
    }
    Component {
        id: range
        RowLayout {
            spacing: 14
            CSlider {
                Layout.preferredWidth: 200
                from: line.row.from
                to: Math.max(typeof line.row.to === "function" ? line.row.to(line.config) : line.row.to, line.value)
                stepSize: line.row.step
                value: line.value
                Accessible.name: line.row.label
                onMoved: line.page.change(line.row, Math.round(value / line.row.step) * line.row.step)
            }
            Text {
                Layout.preferredWidth: 84
                horizontalAlignment: Text.AlignRight
                text: line.row.format(line.value)
                color: Theme.text
                font.family: Theme.font
                font.pixelSize: 14
            }
        }
    }
    Component {
        id: toggle
        Toggle {
            label: line.row.label
            on: !!line.value
            onSwitched: on => line.page.change(line.row, on)
        }
    }
    Component {
        id: hotkey
        HotkeyField {
            implicitWidth: 230
            implicitHeight: 36
            code: line.value
            optional: !!line.row.optional
            allowShift: line.row.shift !== false
            hint: "Appuie sur la touche"
            onEdited: c => line.page.change(line.row, c)
        }
    }
    Component {
        id: field
        CField {
            implicitWidth: 330
            implicitHeight: 36
            text: line.value
            placeholderText: line.row.placeholder || ""
            onEditingFinished: {
                if (text.trim() !== line.value)
                    line.page.change(line.row, text.trim());
                text = Qt.binding(() => line.value);
            }
        }
    }
    Component {
        id: buttons
        Row {
            spacing: 8
            Repeater {
                model: line.row.actions
                PushButton {
                    required property var modelData
                    text: line.page.labelOf(modelData)
                    enabled: line.page.canRun(modelData.id)
                    onClicked: line.page.run(modelData.id)
                }
            }
        }
    }
}
