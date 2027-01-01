import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../../components"
import "../../../next/controls"
import "../shapes.js" as Shapes
import "../options"

// The crosshairs to choose from on the left, how they are shown on the right.
Item {
    id: gallery
    property real sideMargin: 28
    signal opened(var design) // to be changed in the editor
    property var subject: null
    function create() {
        opened({ id: "", name: "Mon viseur", layers: [Shapes.create("cross")] });
    }
    function duplicate(design) {
        const id = crosshairs.save({ id: "", name: design.name + " (copie)", layers: design.layers });
        if (id)
            crosshairs.use(id);
    }
    CMenu {
        id: menu
        CMenuItem {
            text: gallery.subject && gallery.subject.builtin ? "Modifier une copie" : "Modifier"
            onTriggered: gallery.opened(gallery.subject)
        }
        CMenuItem {
            text: "Dupliquer"
            onTriggered: gallery.duplicate(gallery.subject)
        }
        CMenuItem {
            text: "Copier le code"
            onTriggered: crosshairs.copyCode(gallery.subject)
        }
        CMenuItem {
            text: "Supprimer"
            danger: true
            enabled: !!gallery.subject && !gallery.subject.builtin
            onTriggered: removal.open()
        }
    }
    CDialog {
        id: removal
        title: "Supprimer « " + (gallery.subject ? gallery.subject.name : "") + " » ?"
        body: "Les jeux qui l'utilisent reprennent ton viseur habituel."
        acceptText: "Supprimer"
        danger: true
        onAccepted: crosshairs.remove(gallery.subject.id)
    }
    PasteDialog {
        id: paste
        onReceived: design => {
            const id = crosshairs.save(design);
            if (id)
                crosshairs.use(id);
        }
    }
    Flickable {
        anchors.fill: parent
        contentHeight: Math.max(left.implicitHeight, options.implicitHeight) + gallery.sideMargin + 40
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}
        RowLayout {
            id: row
            width: Math.min(parent.width - gallery.sideMargin * 2, 1240)
            x: (parent.width - width) / 2
            y: gallery.sideMargin
            spacing: 36
            ColumnLayout {
                id: left
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                spacing: 28
                GalleryHeader {
                    Layout.fillWidth: true
                    onCreated: gallery.create()
                    onPasted: paste.open()
                    onImported: crosshairs.chooseImages()
                }
                CrosshairGrid {
                    visible: crosshairs.mine.length > 0
                    title: "Les miens"
                    designs: crosshairs.mine
                    current: crosshairs.prefs.current
                    onUsed: id => crosshairs.use(id)
                    onEdited: design => gallery.opened(design)
                    onMore: (design, from) => {
                        gallery.subject = design;
                        menu.popup(from, 0, from.height + 4);
                    }
                }
                CrosshairGrid {
                    title: "Prêts à l'emploi"
                    designs: crosshairs.presets
                    current: crosshairs.prefs.current
                    onUsed: id => crosshairs.use(id)
                    onEdited: design => gallery.opened(design)
                    onMore: (design, from) => {
                        gallery.subject = design;
                        menu.popup(from, 0, from.height + 4);
                    }
                }
            }
            OptionsPanel {
                id: options
                Layout.maximumWidth: implicitWidth
                Layout.alignment: Qt.AlignTop
                onEdited: gallery.opened(crosshairs.current)
            }
        }
    }
}
