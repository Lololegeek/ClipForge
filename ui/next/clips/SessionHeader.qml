import QtQuick
import QtQuick.Layouts
import "../../theme"
import "../controls"
import "../controls/format.js" as Format
import "../controls/bestof.js" as BestOf

// Title of a play session, its actions, and the ruler that places each clip in the time played.
Item {
    id: head
    required property var library
    required property string sessionKey
    readonly property var session: library.sessions[sessionKey] || null
    readonly property bool latest: !!session && !!library.latest && library.latest.clips[0].id === session.clips[0].id
    readonly property bool live: latest && appController.state === "Buffering" && session.game.length > 0 && appController.currentGame === session.game && Date.now() - new Date(session.end).getTime() < 3600000
    signal opened(int clipId)
    signal playAll(var clips)
    signal sort(var clips)
    implicitHeight: column.implicitHeight + 14
    ColumnLayout {
        id: column
        width: parent.width
        y: 6
        spacing: 12
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 3
                Row {
                    spacing: 9
                    Rectangle {
                        visible: head.live
                        anchors.verticalCenter: parent.verticalCenter
                        width: 8
                        height: 8
                        radius: 4
                        color: Theme.accent
                    }
                    Text {
                        text: !head.session ? "" : head.live ? "Partie en cours" : Format.day(head.session.start)
                        color: Theme.text
                        font.family: Theme.font
                        font.pixelSize: 22
                        font.weight: Font.DemiBold
                    }
                }
                Text {
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    text: {
                        const s = head.session;
                        if (!s)
                            return "";
                        const from = Format.hour(s.start), to = Format.hour(s.end);
                        return [Format.gameName(s.game), head.live ? "depuis " + from : from === to ? from : from + " à " + to, Format.plural(s.clips.length, "clip"), s.kills ? Format.plural(s.kills, "kill") : "", Theme.size(s.bytes)].filter(t => t).join(" · ");
                    }
                    color: Theme.secondary
                    font.family: Theme.font
                    font.pixelSize: 14
                }
            }
            PushButton {
                visible: !!head.session && head.session.clips.length > 1
                quiet: true
                iconName: "list"
                text: "Lire à la suite"
                onClicked: head.playAll(head.session.clips.slice().reverse())
            }
            PushButton {
                visible: !!head.session && BestOf.kills(head.session.clips) > 1
                quiet: true
                iconName: "film"
                text: "Best-of"
                tip: "Réunir les meilleurs kills de cette partie dans une vidéo"
                enabled: !appController.bestOfBusy
                onClicked: appController.makeBestOf(BestOf.ids(head.session.clips))
            }
            PushButton {
                readonly property int waiting: head.session ? head.session.unsorted : 0
                visible: waiting > 0
                primary: head.latest
                quiet: !head.latest
                text: head.latest ? "Trier " + Format.plural(waiting, "clip") : "Trier"
                tip: "Garder, jeter ou mettre en favori, au clavier"
                onClicked: head.sort(head.session.clips.filter(c => !c.sorted).reverse())
            }
        }
        SessionRail {
            Layout.fillWidth: true
            library: head.library
            session: head.session
            onOpened: id => head.opened(id)
        }
    }
}
