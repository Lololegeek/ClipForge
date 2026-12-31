import QtQuick
import QtQuick.Layouts
import ClipForge.Playback
import "../../../theme"
import "../../../components"
import "../../../next/controls"
import "../../../next/editor"
import "../controls"

// The crosshair in use and how it is shown.
Rectangle {
    id: panel
    signal edited
    readonly property var prefs: crosshairs.prefs
    implicitWidth: 300
    implicitHeight: column.implicitHeight + 36
    radius: 14
    color: Theme.navigation
    ColumnLayout {
        id: column
        x: 18
        y: 18
        width: panel.implicitWidth - 36 // known at once: texts measured in an empty panel would keep too many lines
        spacing: 12
        SwitchLine {
            label: "Afficher en jeu"
            on: !!panel.prefs.enabled
            onSwitched: on => crosshairs.update({ enabled: on })
        }
        Text {
            Layout.fillWidth: true
            visible: text.length > 0
            text: crosshairs.status
            color: Theme.danger
            wrapMode: Text.Wrap
            font.family: Theme.font
            font.pixelSize: 13
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 150
            radius: Theme.radiusSm
            color: Theme.canvas
            CrosshairItem {
                anchors.fill: parent
                anchors.margins: 8
                design: crosshairs.current
                zoom: 0
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            PushButton {
                Layout.fillWidth: true
                iconName: "edit"
                text: crosshairs.current.builtin ? "Personnaliser" : "Modifier"
                onClicked: panel.edited()
            }
            PushButton {
                iconName: "target"
                text: "Essayer"
                tip: "Au milieu de l'écran pendant 5 secondes"
                onClicked: crosshairs.tryOut()
            }
        }
        Section {
            title: "Réglages"
            Label2 {
                text: "Raccourci pour l'afficher ou le cacher"
            }
            HotkeyField {
                Layout.fillWidth: true
                implicitHeight: 36
                optional: true
                code: panel.prefs.hotkey
                hint: "Appuie sur la touche"
                onEdited: c => crosshairs.update({ hotkey: c })
            }
            SwitchLine {
                label: "Cacher pendant le clic droit"
                on: !!panel.prefs.hideOnAim
                onSwitched: on => crosshairs.update({ hideOnAim: on })
            }
            Label2 {
                text: "Décalage depuis le centre"
            }
            Offsets {
                across: panel.prefs.x
                down: panel.prefs.y
                onMoved: (across, down) => crosshairs.update({ x: across, y: down })
            }
        }
        Section {
            title: "Par jeu"
            GameRules {
                Layout.fillWidth: true
            }
        }
        Section {
            title: "Bon à savoir"
            last: true
            Label2 {
                text: "Certains jeux en ligne interdisent les viseurs ajoutés : vérifie leurs règles avant."
            }
            Label2 {
                text: "Dans le jeu, choisis « plein écran fenêtré ». En plein écran exclusif, Windows ne le montre pas."
            }
            Label2 {
                text: appController.config.mode === "display" ? "Il se voit aussi dans tes clips. Pour l'éviter, choisis la source « Jeu » dans Paramètres." : "Il ne se voit pas dans tes clips."
            }
        }
    }
    component Label2: Text {
        Layout.fillWidth: true
        color: Theme.secondary
        wrapMode: Text.Wrap
        font.family: Theme.font
        font.pixelSize: 13
    }
}
