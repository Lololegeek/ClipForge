import QtQuick
import QtQuick.Layouts
import "../../../theme"
import "../../../next/controls"

ColumnLayout {
    id: header
    signal created
    signal pasted
    signal imported
    spacing: 6
    Text {
        text: "Viseur"
        color: Theme.text
        font.family: Theme.font
        font.pixelSize: 24
        font.weight: Font.DemiBold
    }
    Text {
        Layout.fillWidth: true
        text: "Un viseur au milieu de l'écran, par-dessus tes jeux."
        color: Theme.secondary
        wrapMode: Text.Wrap
        font.family: Theme.font
        font.pixelSize: 14
    }
    Flow {
        Layout.fillWidth: true
        Layout.topMargin: 10
        spacing: 8
        PushButton {
            primary: true
            iconName: "plus"
            text: "Créer un viseur"
            onClicked: header.created()
        }
        PushButton {
            iconName: "folder"
            text: "Importer un PNG"
            tip: "Ou dépose tes images sur la page"
            onClicked: header.imported()
        }
        PushButton {
            iconName: "copy"
            text: "Coller un code"
            onClicked: header.pasted()
        }
    }
}
