import QtQuick
import QtQuick.Layouts
import "../theme"
import "../next/controls"

// Top of the classic settings: tries the new interface, or shows what it brings.
Rectangle {
    id: card
    signal discover
    signal activate
    implicitHeight: row.implicitHeight + 32
    radius: Theme.radius
    color: Theme.surface
    border.color: Theme.line
    RowLayout {
        id: row
        anchors.fill: parent
        anchors.margins: 16
        anchors.leftMargin: 20
        anchors.rightMargin: 20
        spacing: 16
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            Text {
                Layout.fillWidth: true
                text: "Nouvelle interface"
                color: Theme.text
                font.pixelSize: 17
                font.weight: Font.DemiBold
            }
            Text {
                Layout.fillWidth: true
                text: "Clips rangés par partie, tri au clavier et montage direct sur la vidéo. Tu peux revenir ici à tout moment."
                color: Theme.secondary
                wrapMode: Text.Wrap
                font.pixelSize: 13
            }
        }
        ActionButton {
            text: "Découvrir"
            onClicked: card.discover()
        }
        Toggle {
            label: "Nouvelle interface"
            on: !!appController.config.newUi
            onSwitched: card.activate()
        }
    }
}
