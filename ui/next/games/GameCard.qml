import QtQuick
import QtQuick.Layouts
import "../../theme"
import "../../components"
import "../clips"
import "../controls"
import "../controls/format.js" as Format

// A game with its own capture settings, changed in place.
Rectangle {
    id: card
    required property var game     // row of appController.gameList
    required property var profile
    required property var latest   // most recent clip, or null
    property int clips: 0
    signal showClips
    signal more(Item from)
    implicitHeight: 132
    radius: 14
    color: Theme.navigation
    function change(values) {
        appController.saveProfile(game.executable, profile.name || game.title, Object.assign({
            width: profile.width, height: profile.height, fps: profile.fps, bitrate: profile.bitrate, replaySeconds: profile.replaySeconds
        }, values));
    }
    component Choice: ColumnLayout {
        id: choice
        property string label: ""
        property var rows: []
        property var value
        signal picked(var value)
        spacing: 5
        Text {
            text: choice.label
            color: Theme.muted
            font.family: Theme.font
            font.pixelSize: 13
        }
        CCombo {
            implicitWidth: 108
            implicitHeight: 36
            textRole: "name"
            readonly property var list: choice.rows.some(r => r.value === choice.value) ? choice.rows : [{ value: choice.value, name: String(choice.value) }].concat(choice.rows)
            model: list
            currentIndex: list.findIndex(r => r.value === choice.value)
            onActivated: index => choice.picked(list[index].value)
        }
    }
    RowLayout {
        anchors.fill: parent
        anchors.margins: 12
        anchors.rightMargin: 16
        spacing: 20
        ClipThumb {
            Layout.preferredWidth: 192
            Layout.preferredHeight: 108
            source: card.latest ? card.latest.thumbnail || "" : ""
            ground: Theme.navigation
            Rectangle {
                anchors.fill: parent
                visible: !card.latest
                color: Theme.raised
                Text {
                    anchors.centerIn: parent
                    text: card.game.title.charAt(0).toUpperCase()
                    color: Theme.secondary
                    font.family: Theme.font
                    font.pixelSize: 34
                    font.weight: Font.DemiBold
                }
            }
            HoverHandler {
                enabled: card.clips > 0
                cursorShape: Qt.PointingHandCursor
            }
            TapHandler {
                enabled: card.clips > 0
                onTapped: card.showClips()
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 5
            Text {
                Layout.fillWidth: true
                text: card.game.title
                color: Theme.text
                elide: Text.ElideRight
                font.family: Theme.font
                font.pixelSize: 17
                font.weight: Font.DemiBold
            }
            Row {
                spacing: 8
                Rectangle {
                    visible: card.game.running
                    anchors.verticalCenter: parent.verticalCenter
                    width: 8
                    height: 8
                    radius: 4
                    color: Theme.accent
                }
                Text {
                    text: [card.game.running ? "Ouvert" : "", card.clips ? Format.plural(card.clips, "clip") : "Aucun clip"].filter(t => t).join(" · ")
                    color: Theme.muted
                    font.family: Theme.font
                    font.pixelSize: 14
                }
            }
            PushButton {
                visible: card.clips > 0
                Layout.leftMargin: -13
                implicitHeight: 32
                quiet: true
                text: "Voir les clips"
                onClicked: card.showClips()
            }
        }
        Choice {
            label: "Replay"
            rows: [30, 60, 90, 120, 180, 300].map(v => ({ value: v, name: v < 120 ? v + " s" : v / 60 + " min" }))
            value: card.profile.replaySeconds
            onPicked: v => card.change({ replaySeconds: v })
        }
        Choice {
            label: "Image"
            rows: [{ value: 720, name: "720p" }, { value: 1080, name: "1080p" }, { value: 1440, name: "1440p" }, { value: 2160, name: "4K" }, { value: 0, name: "Écran" }]
            value: card.profile.height
            onPicked: v => card.change({ height: v, width: { 0: 0, 720: 1280, 1080: 1920, 1440: 2560, 2160: 3840 }[v] })
        }
        Choice {
            label: "Fluidité"
            rows: [30, 60, 120, 144].map(v => ({ value: v, name: v + " i/s" }))
            value: card.profile.fps
            onPicked: v => card.change({ fps: v })
        }
        PushButton {
            id: menu
            Layout.alignment: Qt.AlignBottom
            Layout.bottomMargin: 16
            quiet: true
            iconName: "more"
            tip: "Autres réglages"
            onClicked: card.more(menu)
        }
    }
}
