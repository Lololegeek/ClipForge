import QtQuick
import QtQuick.Layouts
import "../theme"
import "../next/controls"

// Automatic subtitles: one button, then the progress in its place. The model is downloaded by the first use.
ColumnLayout {
    id: card
    readonly property var maker: appController.subtitles
    readonly property bool busy: maker.state !== "idle"
    readonly property bool made: appController.captions.some(c => c.spoken)
    signal started
    spacing: 8

    function clear() {
        appController.setCaptions(appController.captions.filter(c => !c.spoken));
    }

    RowLayout {
        visible: !card.busy
        Layout.fillWidth: true
        spacing: 6
        PushButton {
            Layout.fillWidth: true
            iconName: "mic"
            text: card.made ? "Refaire les sous-titres" : "Sous-titres automatiques"
            onClicked: {
                card.started();
                appController.makeSubtitles();
            }
        }
        PushButton {
            visible: card.made
            iconName: "trash"
            tip: "Retirer tous les sous-titres automatiques"
            onClicked: card.clear()
        }
    }
    RowLayout {
        visible: card.busy
        Layout.fillWidth: true
        spacing: 10
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 7
            Note {
                color: Theme.text
                text: {
                    const percent = Math.floor(card.maker.progress * 100) + " %";
                    if (card.maker.state === "downloading")
                        return "Téléchargement du modèle : " + percent + " de " + card.maker.sizeMB + " Mo";
                    if (card.maker.state === "checking")
                        return "Vérification du modèle…";
                    if (card.maker.onGpu)
                        return "Écoute sur la carte graphique : " + percent;
                    return card.maker.progress < 0.15 ? "Préparation de l'écoute…" : "Écoute sur le processeur : " + percent;
                }
            }
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 4
                radius: 2
                color: Theme.raised
                Accessible.role: Accessible.ProgressBar
                Accessible.name: "Avancement des sous-titres"
                Rectangle {
                    width: parent.width * Math.min(1, card.maker.progress)
                    height: parent.height
                    radius: 2
                    color: Theme.accent
                }
            }
        }
        PushButton {
            enabled: card.maker.state !== "checking"
            quiet: true
            iconName: "close"
            tip: card.maker.state === "downloading" ? "Arrêter : le téléchargement reprendra où il en était" : "Annuler"
            onClicked: card.maker.cancel()
        }
    }
    Note {
        visible: !card.busy && card.maker.error !== ""
        color: Theme.danger
        text: card.maker.error
    }
    Note {
        visible: !card.busy && !card.maker.installed
        text: "Écrit ce que tu dis, directement sur ton PC. La première fois, un modèle de " + card.maker.sizeMB + " Mo est téléchargé."
    }
    RowLayout {
        visible: !card.busy && card.maker.installed && !card.made
        Layout.fillWidth: true
        spacing: 6
        Note {
            text: removal.sure ? "Supprimer le modèle ? Il faudra le télécharger de nouveau." : "Modèle installé sur ce PC : " + card.maker.sizeMB + " Mo"
        }
        PushButton {
            id: removal
            property bool sure: false
            quiet: true
            danger: sure
            iconName: sure ? "" : "trash"
            text: sure ? "Supprimer" : ""
            tip: sure ? "" : "Supprimer le modèle"
            onVisibleChanged: sure = false
            onHoveredChanged: if (!hovered)
                sure = false
            onClicked: {
                if (sure)
                    card.maker.removeModel();
                sure = !sure;
            }
        }
    }
    component Note: Text {
        Layout.fillWidth: true
        color: Theme.secondary
        wrapMode: Text.Wrap
        font.family: Theme.font
        font.pixelSize: 13
    }
}
