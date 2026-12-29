import QtQuick
import "../next/controls/bestof.js" as BestOf

// Starts a best-of of some clips, shows how far it is, and cancels it.
ActionButton {
    property var clips: []
    readonly property bool working: appController.bestOfBusy
    text: working ? "Annuler le best-of · " + Math.round(appController.bestOfProgress * 100) + " %" : "Best-of"
    enabled: working || BestOf.kills(clips) > 0
    onClicked: working ? appController.cancelBestOf() : appController.makeBestOf(BestOf.ids(clips))
}
