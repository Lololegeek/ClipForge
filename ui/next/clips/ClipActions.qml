import QtQuick
import "../../theme"
import "../../components"
import "../controls/format.js" as Format

// Everything that can be done to a clip outside the editor: context menu, dialogs, and the recycle bin with undo.
Item {
    id: actions
    required property var library
    required property var toasts
    property var clip: ({})
    readonly property bool archive: (clip.path || "").toLowerCase().endsWith(".cfclip")
    signal opened(int clipId)

    function openMenu(id, from) {
        clip = clipLibrary.byId(id);
        if (from)
            menu.popup(from, 0, from.height + 4);
        else
            menu.popup();
    }
    function trash(ids) {
        const names = ids.map(id => library.byId[id] ? library.byId[id].name : "");
        library.picked = {};
        library.hide(ids);
        toasts.show({
            title: ids.length > 1 ? ids.length + " clips à la corbeille" : "Clip à la corbeille",
            sub: ids.length > 1 ? "" : names[0],
            life: 6000,
            actions: [{ name: "Annuler", run: () => actions.library.restore(ids) }],
            ended: () => actions.library.remove(ids)
        });
    }
    function rename(id) {
        clip = clipLibrary.byId(id);
        nameField.text = clip.name;
        renameDialog.open();
        nameField.forceActiveFocus();
        nameField.selectAll();
    }
    function tagMany(ids) {
        tagDialog.ids = ids;
        tagField.text = "";
        tagDialog.open();
        tagField.forceActiveFocus();
    }
    CMenu {
        id: menu
        CMenuItem {
            text: "Ouvrir"
            enabled: !actions.clip.missing
            onTriggered: actions.opened(actions.clip.id)
        }
        CMenuItem {
            text: actions.clip.favorite ? "Retirer des favoris" : "Ajouter aux favoris"
            onTriggered: clipLibrary.favorite(actions.clip.id, !actions.clip.favorite)
        }
        CMenuItem {
            text: "Renommer"
            enabled: !actions.clip.missing
            onTriggered: actions.rename(actions.clip.id)
        }
        CMenuItem {
            text: "Modifier les tags"
            onTriggered: {
                editTags.text = actions.clip.tags || "";
                editTagsDialog.open();
                editTags.forceActiveFocus();
            }
        }
        CMenuSeparator {}
        CMenuItem {
            text: "Copier le fichier"
            enabled: !actions.clip.missing
            onTriggered: appController.copyShareable(actions.clip.path)
        }
        CMenuItem {
            text: "Envoyer sur Discord"
            enabled: !actions.clip.missing
            onTriggered: actions.sendToDiscord(actions.clip.path)
        }
        CMenuItem {
            text: "Envoyer sur mon téléphone"
            enabled: !actions.clip.missing
            onTriggered: appController.sendToPhone(actions.clip.path)
        }
        CMenuItem {
            text: "Exporter en MP4"
            enabled: actions.archive && !actions.clip.missing
            height: actions.archive ? implicitHeight : 0
            visible: actions.archive
            onTriggered: appController.exportMp4(actions.clip.path)
        }
        CMenuItem {
            text: "Afficher dans le dossier"
            onTriggered: appController.reveal(actions.clip.path)
        }
        CMenuItem {
            text: "Copier le chemin"
            onTriggered: appController.copyPath(actions.clip.path)
        }
        CMenuSeparator {}
        CMenuItem {
            text: "Mettre à la corbeille"
            danger: true
            onTriggered: actions.trash([actions.clip.id])
        }
    }
    function sendToDiscord(path) {
        if (appController.config.discordWebhook)
            return appController.sendToDiscord(path);
        toasts.show({
            title: "Aucun salon Discord relié",
            sub: "Colle l'adresse de ton webhook dans Paramètres.",
            actions: [{ name: "Régler", run: () => window.page = 5 }]
        });
    }
    CDialog {
        id: renameDialog
        title: "Renommer le clip"
        acceptText: "Renommer"
        acceptEnabled: nameField.text.trim().length > 0 && !/[<>:"\/\\|?*]/.test(nameField.text)
        onAccepted: if (nameField.text.trim() !== actions.clip.name)
            clipLibrary.rename(actions.clip.id, nameField.text.trim())
        CField {
            id: nameField
            width: parent.width
            onAccepted: renameDialog.submit()
        }
    }
    CDialog {
        id: editTagsDialog
        title: "Tags du clip"
        body: "Sépare les tags par des virgules."
        acceptText: "Enregistrer"
        onAccepted: clipLibrary.tags(actions.clip.id, editTags.text)
        CField {
            id: editTags
            width: parent.width
            placeholderText: "victoire, équipe"
            onAccepted: editTagsDialog.submit()
        }
    }
    CDialog {
        id: tagDialog
        property var ids: []
        title: "Ajouter un tag à " + Format.plural(ids.length, "clip")
        acceptText: "Ajouter"
        acceptEnabled: tagField.text.trim().length > 0
        onAccepted: clipLibrary.tagMany(ids, tagField.text.trim())
        CField {
            id: tagField
            width: parent.width
            onAccepted: tagDialog.submit()
        }
    }
}
