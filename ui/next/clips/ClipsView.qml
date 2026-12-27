import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../theme"
import "../controls"

// The library: filters, then clips grouped by play session.
FocusScope {
    id: view
    required property var library
    required property var actions
    signal opened(int clipId)
    signal sort(var clips)
    Binding {
        target: view.library
        property: "columns"
        value: Math.max(1, Math.min(view.library.wished, Math.floor(list.inner / 200)))
        when: list.width > 0
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 28
        spacing: 0
        ClipTools {
            Layout.fillWidth: true
            Layout.rightMargin: 28
            Layout.topMargin: 14
            Layout.bottomMargin: 10
            library: view.library
        }
        ListView {
            id: list
            readonly property real inner: width - 28
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: view.library.rows
            cacheBuffer: 500
            boundsBehavior: Flickable.StopAtBounds
            topMargin: 4
            bottomMargin: 76
            ScrollBar.vertical: ScrollBar {}
            // The model is replaced when the rows change: keep the same row at the top of the view.
            property int anchorRow: 0
            property real anchorOffset: 0
            Connections {
                target: view.library
                function onAboutToReshape() {
                    list.anchorRow = Math.max(0, list.indexAt(10, list.contentY + 1));
                    const item = list.itemAtIndex(list.anchorRow);
                    list.anchorOffset = item && list.contentY > 0 ? list.contentY - item.y : 0;
                }
                function onReshaped() {
                    if (list.anchorRow === 0 && list.anchorOffset <= 0)
                        return list.positionViewAtBeginning();
                    list.positionViewAtIndex(Math.min(list.anchorRow, list.count - 1), ListView.Beginning);
                    list.contentY += list.anchorOffset;
                    list.returnToBounds();
                }
            }
            delegate: Loader {
                id: line
                required property var modelData
                width: list.inner
                sourceComponent: modelData.kind === "head" ? header : cards
                Component {
                    id: header
                    SessionHeader {
                        library: view.library
                        sessionKey: line.modelData.key
                        onOpened: id => view.opened(id)
                        onPlayAll: clips => window.playClips(clips.filter(c => !c.missing))
                        onSort: clips => view.sort(clips)
                    }
                }
                Component {
                    id: cards
                    ClipRow {
                        library: view.library
                        ids: line.modelData.ids
                        lead: line.modelData.kind === "lead"
                        columns: view.library.columns
                        onOpened: id => view.opened(id)
                        onMenuRequested: (id, from) => view.actions.openMenu(id, from)
                    }
                }
            }
        }
    }
    ColumnLayout {
        anchors.centerIn: parent
        visible: view.library.clips.length === 0
        width: Math.min(420, parent.width - 60)
        spacing: 12
        Text {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: view.library.query ? "Rien pour « " + view.library.query + " »" : view.library.filtered ? "Aucun clip ici" : "Ton premier clip arrive ici"
            color: Theme.text
            font.family: Theme.font
            font.pixelSize: 22
            font.weight: Font.DemiBold
        }
        Text {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: view.library.filtered ? "Essaie un autre jeu ou enlève les filtres." : "Lance une partie, appuie sur " + appController.keyName(appController.config.saveKey) + ", ou dépose une vidéo dans la fenêtre."
            color: Theme.secondary
            font.family: Theme.font
            font.pixelSize: 14
        }
        PushButton {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 6
            text: view.library.filtered ? "Enlever les filtres" : "Importer une vidéo"
            onClicked: view.library.filtered ? view.library.clearFilters() : appController.importVideos()
        }
    }
    SelectionBar {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 22
        library: view.library
        actions: view.actions
    }
    // Keys act on the selection, or on the focused or pointed card.
    readonly property var targets: library.pickedIds.length ? library.pickedIds : library.hot ? [library.hot] : []
    Shortcut {
        enabled: view.visible && view.enabled && view.library.pickedIds.length > 0
        sequence: "Escape"
        onActivated: view.library.picked = {}
    }
    Shortcut {
        enabled: view.visible && view.enabled
        sequences: [StandardKey.SelectAll]
        onActivated: view.library.pickAll()
    }
    Shortcut {
        enabled: view.visible && view.enabled && view.targets.length > 0
        sequence: "Delete"
        onActivated: view.actions.trash(view.targets)
    }
    Shortcut {
        enabled: view.visible && view.enabled && view.targets.length === 1
        sequence: "F2"
        onActivated: view.actions.rename(view.targets[0])
    }
    Shortcut {
        enabled: view.visible && view.enabled && view.targets.length === 1
        sequences: [StandardKey.Copy]
        onActivated: appController.copyShareable(view.library.byId[view.targets[0]].path)
    }
}
