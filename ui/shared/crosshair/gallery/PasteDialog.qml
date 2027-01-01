import QtQuick
import QtQuick.Layouts
import ClipForge.Playback
import "../../../theme"
import "../../../components"

// A crosshair received as a code: shown before it is kept.
CDialog {
    id: dialog
    signal received(var design)
    readonly property var design: crosshairs.readCode(code.text)
    readonly property bool found: (design.layers || []).length > 0
    title: "Coller un code"
    body: "Un code commence par CFV1. Un ami te l'envoie depuis « Copier le code »."
    acceptText: "Ajouter"
    acceptEnabled: found
    onAboutToShow: {
        const text = crosshairs.clipboard();
        code.text = (crosshairs.readCode(text).layers || []).length ? text.trim() : "";
        code.forceActiveFocus();
    }
    onAccepted: received(design)
    CField {
        id: code
        Layout.fillWidth: true
        placeholderText: "CFV1-…"
        maximumLength: 2000000
        font.family: Theme.mono
        Accessible.name: "Code du viseur"
    }
    Rectangle {
        visible: code.text.length > 0
        Layout.fillWidth: true
        Layout.preferredHeight: 120
        radius: Theme.radiusSm
        color: Theme.canvas
        CrosshairItem {
            anchors.fill: parent
            anchors.margins: 10
            design: dialog.design
            zoom: 0
        }
        Text {
            anchors.centerIn: parent
            visible: !dialog.found
            text: "Ce code n'est pas celui d'un viseur."
            color: Theme.secondary
            font.family: Theme.font
            font.pixelSize: 14
        }
    }
}
