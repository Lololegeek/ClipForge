import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../theme"
import "../../components"
import "../controls"
import "../controls/format.js" as Format

RowLayout {
    id: header
    required property var view
    readonly property var clip: view.clip
    readonly property bool listed: !!clip.id
    function openShare() {
        share.toggleFrom(shareButton);
    }
    function editName() {
        title.forceActiveFocus();
        title.selectAll();
    }
    spacing: 4
    PushButton {
        Layout.leftMargin: 10
        Layout.topMargin: 8
        Layout.bottomMargin: 12
        quiet: true
        iconName: "back"
        tip: "Retour aux clips (Échap)"
        onClicked: header.view.back()
    }
    ColumnLayout {
        Layout.fillWidth: true
        spacing: 0
        TextField {
            id: title
            Layout.fillWidth: true
            Layout.maximumWidth: 460
            implicitHeight: 26
            topPadding: 0
            bottomPadding: 0
            leftPadding: 6
            readOnly: !header.listed
            text: header.clip.name || ""
            color: Theme.text
            selectionColor: Theme.accent
            selectedTextColor: Theme.canvas
            font.family: Theme.font
            font.pixelSize: 16
            font.weight: Font.DemiBold
            Accessible.name: "Nom du clip"
            onEditingFinished: {
                header.view.rename(text);
                text = Qt.binding(() => header.clip.name || "");
            }
            Keys.onReturnPressed: {
                editingFinished();
                header.view.forceActiveFocus();
            }
            Keys.onEscapePressed: {
                text = Qt.binding(() => header.clip.name || "");
                header.view.forceActiveFocus();
            }
            background: Rectangle {
                radius: 5
                color: title.activeFocus || title.hovered && !title.readOnly ? Theme.navigation : "transparent"
                border.width: title.activeFocus ? 1 : 0
                border.color: Theme.accent
            }
        }
        Text {
            Layout.fillWidth: true
            Layout.leftMargin: 6
            elide: Text.ElideRight
            text: header.listed ? [Format.gameName(header.clip.game), Theme.date(header.clip.created), Theme.size(header.clip.size)].join(" · ") : "Ce fichier n'est pas dans la bibliothèque"
            color: Theme.muted
            font.family: Theme.font
            font.pixelSize: 13
        }
    }
    PushButton {
        readonly property var other: header.view.library.neighbour(header.clip.id, -1)
        quiet: true
        iconName: "back"
        tip: "Clip précédent"
        enabled: !!other
        onClicked: appController.openClipId(other.id)
    }
    PushButton {
        readonly property var other: header.view.library.neighbour(header.clip.id, 1)
        quiet: true
        iconName: "next"
        tip: "Clip suivant"
        enabled: !!other
        onClicked: appController.openClipId(other.id)
    }
    PushButton {
        quiet: true
        visible: header.listed
        iconName: "star"
        iconFilled: !!header.clip.favorite
        tone: header.clip.favorite ? Theme.accent : Theme.text
        tip: header.clip.favorite ? "Retirer des favoris" : "Ajouter aux favoris"
        onClicked: clipLibrary.favorite(header.clip.id, !header.clip.favorite)
    }
    PushButton {
        id: more
        quiet: true
        iconName: "more"
        tip: "Autres actions"
        onClicked: menu.popup(more, 0, more.height + 6)
        CMenu {
            id: menu
            CMenuItem {
                text: "Enregistrer cette image en PNG"
                onTriggered: appController.captureFrame(header.view.now)
            }
            CMenuItem {
                text: "Afficher dans le dossier"
                onTriggered: appController.reveal(appController.selected.path)
            }
            CMenuItem {
                text: "Copier le chemin"
                onTriggered: appController.copyPath(appController.selected.path)
            }
            CMenuSeparator {}
            CMenuItem {
                text: "Enregistrer le montage"
                onTriggered: appController.saveProject()
            }
            CMenuItem {
                text: "Ouvrir un montage"
                onTriggered: appController.loadProject()
            }
            CMenuSeparator {}
            CMenuItem {
                text: "Mettre à la corbeille"
                danger: true
                enabled: header.listed
                onTriggered: header.view.trash()
            }
        }
    }
    PushButton {
        Layout.leftMargin: 6
        iconName: "copy"
        text: "Copier"
        tip: "Copier la vidéo d'origine (Ctrl+C)"
        onClicked: appController.copyShareable(appController.selected.path)
    }
    PushButton {
        id: shareButton
        Layout.leftMargin: 2
        Layout.rightMargin: 14
        primary: true
        iconName: "share"
        text: "Partager"
        tip: "Exporter ou envoyer le montage (Ctrl+E)"
        onClicked: header.openShare()
    }
    SharePanel {
        id: share
        view: header.view
    }
}
