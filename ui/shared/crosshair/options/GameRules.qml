import QtQuick
import QtQuick.Layouts
import "../../../theme"
import "../../../components"
import "../../../next/controls"

// Games with a crosshair of their own, or none.
ColumnLayout {
    id: rules
    readonly property var others: appController.gameList.filter(g => !crosshairs.games.some(r => r.executable === g.executable.toLowerCase()))
    spacing: 10
    Text {
        Layout.fillWidth: true
        visible: crosshairs.games.length === 0
        text: "Le même viseur dans tous tes jeux."
        color: Theme.secondary
        wrapMode: Text.Wrap
        font.family: Theme.font
        font.pixelSize: 13
    }
    Repeater {
        model: crosshairs.games
        GameRule {
            required property var modelData
            Layout.fillWidth: true
            rule: modelData
        }
    }
    PushButton {
        id: add
        Layout.fillWidth: true
        iconName: "plus"
        text: "Ajouter un jeu"
        onClicked: {
            appController.refreshWindows();
            menu.popup(add, 0, add.height + 4);
        }
    }
    CMenu {
        id: menu
        CMenuItem {
            enabled: false
            height: rules.others.length ? 0 : implicitHeight
            visible: !rules.others.length
            text: "Lance ton jeu, il apparaîtra ici"
        }
        Instantiator {
            model: rules.others.slice(0, 14)
            delegate: CMenuItem {
                required property var modelData
                text: modelData.title
                onTriggered: crosshairs.setGame(modelData.executable, { name: modelData.title, design: "", x: crosshairs.prefs.x, y: crosshairs.prefs.y })
            }
            onObjectAdded: (index, object) => menu.addItem(object)
            onObjectRemoved: (index, object) => menu.removeItem(object)
        }
    }
}
