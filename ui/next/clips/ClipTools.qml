import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../theme"
import "../../components"
import "../controls"

// Filters on the left (games, favourites, search), display and import on the right.
RowLayout {
    id: tools
    required property var library
    readonly property var orders: ({ created: "Date", duration: "Durée", size: "Taille", name: "Nom" })
    spacing: 6
    Flickable {
        Layout.fillWidth: true
        implicitHeight: 34
        contentWidth: chips.width
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        flickableDirection: Flickable.HorizontalFlick
        WheelHandler {
            onWheel: event => {
                const f = parent, max = Math.max(0, f.contentWidth - f.width);
                f.contentX = Math.max(0, Math.min(max, f.contentX - (event.angleDelta.y || event.angleDelta.x)));
            }
        }
        Row {
            id: chips
            spacing: 4
            Chip {
                visible: tools.library.query.length > 0
                active: true
                text: "« " + tools.library.query + " »"
                endIcon: "close"
                Accessible.name: "Enlever la recherche"
                onClicked: tools.library.query = ""
            }
            Chip {
                text: "Tous"
                count: tools.library.totals.count
                active: tools.library.game === "*" && !tools.library.favorites
                onClicked: tools.library.show({ query: tools.library.query })
            }
            Chip {
                iconName: "star"
                text: "Favoris"
                count: tools.library.totals.favorites
                active: tools.library.favorites
                onClicked: tools.library.favorites = !tools.library.favorites
            }
            Repeater {
                model: clipLibrary.gameList
                Chip {
                    required property var modelData
                    text: modelData.game || "Sans jeu"
                    count: modelData.count
                    active: tools.library.game === modelData.game
                    onClicked: tools.library.game = active ? "*" : modelData.game
                }
            }
        }
    }
    PushButton {
        id: order
        quiet: true
        text: tools.orders[tools.library.order]
        iconName: "down"
        tip: "Trier par"
        onClicked: orderMenu.popup(order, 0, order.height + 6)
        CMenu {
            id: orderMenu
            Repeater {
                model: Object.keys(tools.orders)
                CMenuItem {
                    required property string modelData
                    text: tools.orders[modelData] + (tools.library.order === modelData ? "  ✓" : "")
                    onTriggered: tools.library.order = modelData
                }
            }
        }
    }
    CSlider {
        implicitWidth: 96
        from: 2
        to: 6
        stepSize: 1
        snapMode: Slider.SnapAlways
        value: 8 - tools.library.wished
        onMoved: tools.library.wished = 8 - Math.round(value)
        Accessible.name: "Taille des vignettes"
        Tip {
            visible: parent.hovered && !parent.pressed
            text: "Taille des vignettes"
        }
    }
    PushButton {
        iconName: "plus"
        text: "Importer"
        tip: "Ajouter des vidéos, ou dépose-les dans la fenêtre"
        onClicked: appController.importVideos()
    }
}
