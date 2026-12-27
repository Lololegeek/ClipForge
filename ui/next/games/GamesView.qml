import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../theme"
import "../../components"
import "../controls"

// Games that start the replay by themselves, then the programs open right now.
FocusScope {
    id: page
    required property var library
    property bool others: false
    property var subject: ({})
    readonly property var profiles: appController.config.profiles || ({})
    readonly property var mine: appController.gameList.filter(g => profiles[g.executable.toLowerCase()])
    readonly property var found: appController.gameList.filter(g => !profiles[g.executable.toLowerCase()] && (g.game || others))
    readonly property int hiddenCount: appController.gameList.filter(g => !profiles[g.executable.toLowerCase()] && !g.game).length
    // game name -> {count, latest}
    readonly property var stats: {
        library.clips; // follows the library
        const out = {};
        for (const c of clipLibrary.browse("", "*", false)) {
            const s = out[c.game] || (out[c.game] = { count: 0, latest: c });
            ++s.count;
        }
        return out;
    }
    function statsOf(game) {
        const p = profiles[game.executable.toLowerCase()];
        return stats[game.title] || p && stats[p.name] || { count: 0, latest: null };
    }
    function nameOf(game) {
        const p = profiles[game.executable.toLowerCase()];
        return stats[game.title] || !p ? game.title : p.name;
    }
    Component.onCompleted: appController.refreshWindows()
    Connections {
        target: appController
        function onConfigChanged() {
            appController.refreshWindows();
        }
    }
    GameDialog {
        id: dialog
        objectName: "gameDialog"
    }
    CMenu {
        id: menu
        CMenuItem {
            text: "Tous les réglages"
            onTriggered: dialog.openFor(page.subject.executable, page.subject.title)
        }
        CMenuItem {
            text: "Retirer ce jeu"
            danger: true
            onTriggered: appController.removeProfile(page.subject.executable)
        }
    }
    Flickable {
        anchors.fill: parent
        contentHeight: column.implicitHeight + 68
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}
        ColumnLayout {
            id: column
            width: Math.min(parent.width - 56, 1120)
            x: (parent.width - width) / 2
            y: 28
            spacing: 10
            RowLayout {
                Layout.fillWidth: true
                Layout.bottomMargin: 12
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    Text {
                        text: "Jeux"
                        color: Theme.text
                        font.family: Theme.font
                        font.pixelSize: 24
                        font.weight: Font.DemiBold
                    }
                    Text {
                        Layout.fillWidth: true
                        text: "Le replay s'active tout seul quand un de ces jeux démarre."
                        color: Theme.secondary
                        wrapMode: Text.Wrap
                        font.family: Theme.font
                        font.pixelSize: 14
                    }
                }
                Text {
                    text: "Automatique"
                    color: Theme.secondary
                    font.family: Theme.font
                    font.pixelSize: 14
                }
                Toggle {
                    label: "Activer le replay quand un de mes jeux démarre"
                    on: !!appController.config.autoCapture
                    onSwitched: on => appController.update({ autoCapture: on })
                }
            }
            Repeater {
                model: page.mine
                GameCard {
                    required property var modelData
                    readonly property var stat: page.statsOf(modelData)
                    Layout.fillWidth: true
                    game: modelData
                    profile: page.profiles[modelData.executable.toLowerCase()] || ({})
                    latest: stat.latest
                    clips: stat.count
                    onShowClips: {
                        page.library.show({ game: page.nameOf(modelData) });
                        window.page = 1;
                    }
                    onMore: from => {
                        page.subject = modelData;
                        menu.popup(from, 0, from.height + 6);
                    }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: page.mine.length ? 22 : 0
                Layout.bottomMargin: 4
                Text {
                    Layout.fillWidth: true
                    text: page.found.length ? "Ouverts en ce moment" : page.mine.length ? "Aucun autre jeu ouvert" : "Lance ton jeu, il apparaîtra ici"
                    color: Theme.text
                    font.family: Theme.font
                    font.pixelSize: 18
                    font.weight: Font.DemiBold
                }
                PushButton {
                    text: "Actualiser"
                    onClicked: appController.refreshWindows()
                }
            }
            Repeater {
                model: page.found
                Rectangle {
                    id: row
                    required property var modelData
                    Layout.fillWidth: true
                    implicitHeight: 62
                    radius: 12
                    color: Theme.navigation
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 18
                        anchors.rightMargin: 14
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Text {
                                Layout.fillWidth: true
                                text: row.modelData.title
                                color: Theme.text
                                elide: Text.ElideRight
                                font.family: Theme.font
                                font.pixelSize: 14
                                font.weight: Font.Medium
                            }
                            Text {
                                Layout.fillWidth: true
                                text: row.modelData.executable
                                color: Theme.muted
                                elide: Text.ElideMiddle
                                font.family: Theme.font
                                font.pixelSize: 13
                            }
                        }
                        PushButton {
                            iconName: "plus"
                            text: "Ajouter"
                            onClicked: dialog.openFor(row.modelData.executable, row.modelData.title)
                        }
                    }
                }
            }
            PushButton {
                visible: page.others || page.hiddenCount > 0
                quiet: true
                text: page.others ? "Masquer les autres applications" : "Voir les autres applications (" + page.hiddenCount + ")"
                onClicked: page.others = !page.others
            }
        }
    }
}
