import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme"
import "../next/clips"
import "../next/controls"
import "../next/controls/format.js" as Format

// Kills over time: the week, the records, the best clip and each game.
FocusScope {
    id: page
    property real sideMargin: 28
    property var stats: ({ total: 0, week: 0, before: 0, sessions: 0, days: [], games: [] })
    readonly property var clip: stats.clip || null
    signal opened(int clipId)
    function load() {
        stats = clipLibrary.killStats();
    }
    Component.onCompleted: load()
    Connections {
        target: clipLibrary
        function onEdited() {
            later.restart();
        }
    }
    Timer {
        id: later
        interval: 200
        onTriggered: page.load()
    }
    readonly property string trend: {
        const gap = stats.week - stats.before;
        if (!stats.before)
            return "sur les 7 derniers jours";
        return "sur les 7 derniers jours, " + (gap === 0 ? "autant que" : Math.abs(gap) + (gap > 0 ? " de plus que" : " de moins que")) + " la semaine d'avant";
    }
    readonly property var records: [
        { name: "Meilleure partie", row: stats.bestSession },
        { name: "Plus longue série", row: stats.bestStreak },
        { name: "Meilleure journée", row: stats.bestDay }
    ].filter(r => r.row && r.row.kills)

    component Heading: Text {
        color: Theme.text
        font.family: Theme.font
        font.pixelSize: 17
        font.weight: Font.DemiBold
    }
    component Note: Text {
        color: Theme.secondary
        font.family: Theme.font
        font.pixelSize: 14
        elide: Text.ElideRight
    }
    component Cell: Text {
        Layout.preferredWidth: 96
        horizontalAlignment: Text.AlignRight
        color: Theme.text
        font.family: Theme.font
        font.pixelSize: 14
        font.features: { "tnum": 1 }
    }
    Flickable {
        anchors.fill: parent
        visible: page.stats.total > 0
        contentHeight: column.implicitHeight + 60
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}
        ColumnLayout {
            id: column
            width: Math.min(parent.width - page.sideMargin * 2, 1120)
            x: (parent.width - width) / 2
            y: page.sideMargin
            spacing: 36
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    text: Format.plural(page.stats.week, "kill")
                    color: Theme.text
                    font.family: Theme.font
                    font.pixelSize: 40
                    font.weight: Font.DemiBold
                }
                Note {
                    Layout.fillWidth: true
                    text: page.trend
                }
                KillDays {
                    Layout.fillWidth: true
                    Layout.topMargin: 16
                    days: page.stats.days
                }
            }
            GridLayout {
                Layout.fillWidth: true
                columns: page.clip ? 2 : 1
                columnSpacing: 48
                ColumnLayout {
                    visible: !!page.clip
                    Layout.alignment: Qt.AlignTop
                    Layout.preferredWidth: 380
                    Layout.maximumWidth: 420
                    spacing: 10
                    Heading {
                        text: "Meilleur clip de la semaine"
                    }
                    AbstractButton {
                        id: best
                        Layout.fillWidth: true
                        implicitHeight: width * 0.5625
                        Accessible.name: page.clip ? "Ouvrir " + page.clip.name : ""
                        onClicked: page.opened(page.clip.id)
                        HoverHandler {
                            id: over
                            cursorShape: Qt.PointingHandCursor
                        }
                        contentItem: ClipThumb {
                            source: page.clip ? page.clip.thumbnail || "" : ""
                            ground: Theme.canvas
                            radius: 10
                        }
                        Rectangle {
                            anchors.centerIn: parent
                            width: 54
                            height: 54
                            radius: 27
                            color: "#cc0c0c0e"
                            opacity: over.hovered || best.visualFocus ? 1 : 0
                            Behavior on opacity {
                                NumberAnimation { duration: Theme.time(120) }
                            }
                            Icon {
                                anchors.centerIn: parent
                                name: "play"
                                size: 24
                                color: "#f3f3f5"
                            }
                        }
                    }
                    Text {
                        Layout.fillWidth: true
                        text: page.clip ? page.clip.name : ""
                        color: Theme.text
                        elide: Text.ElideRight
                        font.family: Theme.font
                        font.pixelSize: 15
                        font.weight: Font.Medium
                    }
                    Note {
                        Layout.fillWidth: true
                        text: page.clip ? [Format.plural(page.clip.kills.length, "kill"), Format.gameName(page.clip.game), Theme.date(page.clip.created)].join(" · ") : ""
                    }
                }
                ColumnLayout {
                    Layout.alignment: Qt.AlignTop
                    Layout.fillWidth: true
                    spacing: 10
                    Heading {
                        text: "Records"
                    }
                    Repeater {
                        model: page.records
                        RowLayout {
                            required property var modelData
                            Layout.fillWidth: true
                            Layout.topMargin: 4
                            spacing: 16
                            Text {
                                Layout.minimumWidth: 36
                                text: modelData.row.kills
                                color: Theme.text
                                font.family: Theme.font
                                font.pixelSize: 28
                                font.weight: Font.DemiBold
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 1
                                Text {
                                    text: modelData.name
                                    color: Theme.text
                                    font.family: Theme.font
                                    font.pixelSize: 15
                                }
                                Note {
                                    Layout.fillWidth: true
                                    text: [modelData.row.game, Format.day(modelData.row.at).toLowerCase()].filter(t => t).join(", ")
                                }
                            }
                        }
                    }
                    Note {
                        Layout.fillWidth: true
                        Layout.topMargin: 10
                        text: Format.plural(page.stats.total, "kill") + " en " + Format.plural(page.stats.sessions, "partie") + " depuis le début"
                    }
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0
                RowLayout {
                    Layout.fillWidth: true
                    Layout.bottomMargin: 6
                    Heading {
                        Layout.fillWidth: true
                        text: "Par jeu"
                    }
                    Repeater {
                        model: ["Kills", "Parties", "Par partie", "Record"]
                        Cell {
                            required property string modelData
                            text: modelData
                            color: Theme.secondary
                            font.pixelSize: 13
                        }
                    }
                }
                Repeater {
                    model: page.stats.games
                    RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.preferredHeight: 40
                        Text {
                            Layout.fillWidth: true
                            text: Format.gameName(modelData.game)
                            color: Theme.text
                            elide: Text.ElideRight
                            font.family: Theme.font
                            font.pixelSize: 14
                        }
                        Cell {
                            text: modelData.kills
                            font.weight: Font.DemiBold
                        }
                        Cell {
                            text: modelData.sessions
                        }
                        Cell {
                            text: modelData.average.toFixed(1).replace(".", ",")
                        }
                        Cell {
                            text: modelData.best
                        }
                    }
                }
            }
        }
    }
    ColumnLayout {
        visible: page.stats.total === 0
        anchors.centerIn: parent
        width: Math.min(420, parent.width - 60)
        spacing: 12
        Text {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: "Pas encore de kill"
            color: Theme.text
            font.family: Theme.font
            font.pixelSize: 22
            font.weight: Font.DemiBold
        }
        Text {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: appController.config.killDetection ? "Tes kills s'ajoutent ici pendant que tu joues, replay actif." : "Active le repérage des kills pour remplir cette page pendant que tu joues."
            color: Theme.secondary
            font.family: Theme.font
            font.pixelSize: 14
        }
        PushButton {
            visible: !appController.config.killDetection
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 6
            text: "Ouvrir les réglages"
            onClicked: window.page = 5
        }
    }
}
