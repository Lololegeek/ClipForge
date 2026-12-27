import QtQuick
import "../../theme"
import "../controls"
import "../controls/format.js" as Format

// Actions on the selected clips, floating at the bottom of the page.
Rectangle {
    id: bar
    required property var library
    required property var actions
    readonly property var ids: library.pickedIds
    readonly property bool allFavorites: ids.length > 0 && ids.every(id => library.byId[id] && library.byId[id].favorite)
    visible: opacity > 0
    opacity: ids.length > 0 ? 1 : 0
    width: row.width + 22
    height: 48
    radius: 12
    color: Theme.surface
    border.color: Theme.edge
    Behavior on opacity {
        NumberAnimation {
            duration: Theme.time(120)
        }
    }
    Row {
        id: row
        x: 16
        anchors.verticalCenter: parent.verticalCenter
        spacing: 2
        Text {
            anchors.verticalCenter: parent.verticalCenter
            rightPadding: 10
            text: Format.plural(Math.max(1, bar.ids.length), "clip sélectionné", "clips sélectionnés")
            color: Theme.text
            font.family: Theme.font
            font.pixelSize: 14
            font.weight: Font.Medium
        }
        PushButton {
            quiet: true
            text: "Tout sélectionner"
            visible: bar.ids.length < bar.library.clips.length
            onClicked: bar.library.pickAll()
        }
        PushButton {
            quiet: true
            iconName: "star"
            text: bar.allFavorites ? "Retirer des favoris" : "Favoris"
            onClicked: clipLibrary.favoriteMany(bar.ids, !bar.allFavorites)
        }
        PushButton {
            quiet: true
            iconName: "plus"
            text: "Tag"
            onClicked: bar.actions.tagMany(bar.ids)
        }
        PushButton {
            quiet: true
            iconName: "list"
            text: "Lire"
            onClicked: window.playClips(bar.library.clips.filter(c => bar.library.picked[c.id] && !c.missing))
        }
        PushButton {
            quiet: true
            danger: true
            iconName: "trash"
            text: "Corbeille"
            onClicked: bar.actions.trash(bar.ids)
        }
        PushButton {
            quiet: true
            iconName: "close"
            tip: "Terminer la sélection (Échap)"
            onClicked: bar.library.picked = {}
        }
    }
}
