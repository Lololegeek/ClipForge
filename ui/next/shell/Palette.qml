import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../theme"
import "../clips"
import "../controls"
import "../controls/format.js" as Format
import "../settings/catalog.js" as Catalog
import "replay.js" as Replay

// Ctrl+K: clips, actions and settings in one search.
Popup {
    id: palette
    required property var library
    signal clipChosen(int clipId)
    signal settingRequested(string key)
    signal sortRequested(var clips)
    parent: Overlay.overlay
    x: Math.round((parent.width - width) / 2)
    y: Math.round(parent.height * 0.12)
    width: Math.min(620, parent.width - 24)
    modal: true
    focus: true
    padding: 0
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    Overlay.modal: Rectangle {
        color: "#a8060608"
    }
    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.time(110) }
        NumberAnimation { property: "scale"; from: Theme.motion ? 0.98 : 1; to: 1; duration: Theme.time(140); easing.type: Easing.OutCubic }
    }
    exit: Transition {
        NumberAnimation { property: "opacity"; from: 1; to: 0; duration: Theme.time(80) }
    }
    background: Rectangle {
        radius: 14
        color: Theme.navigation
        border.color: Theme.edge
    }
    property var rows: []
    onAboutToShow: {
        input.text = "";
        search();
        input.forceActiveFocus();
    }
    function actions() {
        const unsorted = library.latest ? library.latest.clips.filter(c => !c.sorted).reverse() : [];
        const running = Replay.running(appController.state), key = appController.config;
        return [
            running && { name: "Garder le clip", icon: "check", keys: appController.keyName(key.saveKey), run: () => appController.saveReplay() },
            running && { name: "Garder tout le replay", icon: "check", keys: appController.keyName(key.saveKey | 0x40000), run: () => appController.saveFull() },
            { name: running ? "Mettre le replay en pause" : "Activer le replay", icon: running ? "pause" : "play", run: () => running ? appController.stop() : appController.start() },
            unsorted.length && { name: "Trier la dernière partie, " + unsorted.length + " à voir", icon: "list", run: () => palette.sortRequested(unsorted) },
            { name: "Voir les clips avec des kills", icon: "target", run: () => { palette.library.show({ minKills: 1 }); window.page = 1; } },
            { name: "Voir mes statistiques", icon: "chart", run: () => window.page = 6 },
            { name: "Voir les favoris", icon: "star", run: () => { palette.library.show({ favorites: true }); window.page = 1; } },
            { name: "Importer une vidéo", icon: "plus", run: () => appController.importVideos() },
            { name: "Lire tous les clips à la suite", icon: "list", run: () => window.playClips(palette.library.clips.filter(c => !c.missing).reverse()) },
            { name: "Régler mes jeux", icon: "gear", run: () => window.page = 4 },
            { name: "Choisir ou créer un viseur", icon: "target", run: () => window.page = 7 },
            { name: "Ouvrir le dossier des clips", icon: "folder", run: () => appController.reveal("") }
        ].filter(a => a);
    }
    function search() {
        const text = input.text.trim(), q = Format.fold(text), has = s => Format.fold(s).includes(q);
        const out = [], add = (title, items) => {
            if (items.length)
                out.push({ title: title });
            for (const i of items)
                out.push(i);
        };
        const clips = clipLibrary.browse(text, "*", false).filter(c => !palette.library.hidden[c.id] && !c.missing).slice(0, text ? 6 : 4).map(c => ({
            name: c.name, sub: Format.gameName(c.game) + ", " + Theme.date(c.created).toLowerCase(), image: c.thumbnail || "", clip: true, keys: Theme.duration(c.duration), run: () => palette.clipChosen(c.id)
        }));
        if (text && clips.length)
            clips.push({ name: "Filtrer la bibliothèque par « " + text + " »", icon: "search", run: () => { palette.library.show({ query: text }); window.page = 1; } });
        add("Clips", clips);
        add("Actions", actions().filter(a => has(a.name)));
        if (text)
            add("Réglages", Catalog.search(has, appController.config).slice(0, 5).map(r => ({ name: r.label, sub: r.section, icon: "gear", run: () => palette.settingRequested(r.key) })));
        rows = out;
        list.currentIndex = out.length ? 1 : -1;
        list.positionViewAtBeginning();
    }
    function move(step) {
        let i = list.currentIndex;
        for (let n = 0; n < rows.length; ++n) {
            i = (i + step + rows.length) % rows.length;
            if (!rows[i].title)
                break;
        }
        list.currentIndex = i;
        if (i === 1)
            list.positionViewAtBeginning();
    }
    function pick(index) {
        const row = rows[index];
        if (!row || row.title)
            return;
        close();
        row.run();
    }
    contentItem: ColumnLayout {
        spacing: 0
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 16
            Layout.rightMargin: 16
            spacing: 12
            Icon {
                name: "search"
                color: Theme.muted
            }
            TextField {
                id: input
                Layout.fillWidth: true
                implicitHeight: 54
                placeholderText: "Clip, action ou réglage"
                placeholderTextColor: Theme.muted
                color: Theme.text
                selectionColor: Theme.accent
                selectedTextColor: Theme.canvas
                font.family: Theme.font
                font.pixelSize: 16
                background: null
                onTextEdited: delay.restart()
                Keys.onDownPressed: palette.move(1)
                Keys.onUpPressed: palette.move(-1)
                Keys.onReturnPressed: {
                    if (delay.running) {
                        delay.stop();
                        palette.search();
                    }
                    palette.pick(list.currentIndex);
                }
            }
            Kbd {
                text: "Échap"
            }
        }
        Timer {
            id: delay
            interval: 90
            onTriggered: palette.search()
        }
        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: Theme.line
        }
        ListView {
            id: list
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(contentHeight + 12, palette.parent.height * 0.6)
            clip: true
            topMargin: 6
            bottomMargin: 6
            boundsBehavior: Flickable.StopAtBounds
            highlightMoveDuration: 0
            model: palette.rows
            delegate: Item {
                id: line
                required property var modelData
                required property int index
                width: ListView.view.width
                height: modelData.title ? 32 : 46
                Text {
                    visible: !!line.modelData.title
                    x: 16
                    y: 10
                    text: line.modelData.title || ""
                    color: Theme.muted
                    font.family: Theme.font
                    font.pixelSize: 13
                }
                Rectangle {
                    visible: !line.modelData.title
                    anchors.fill: parent
                    anchors.leftMargin: 6
                    anchors.rightMargin: 6
                    radius: Theme.radiusSm
                    color: line.ListView.isCurrentItem ? Theme.raised : "transparent"
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 10
                        spacing: 12
                        ClipThumb {
                            visible: !!line.modelData.clip
                            Layout.preferredWidth: 58
                            Layout.preferredHeight: 33
                            source: line.modelData.image || ""
                            ground: parent.parent.color.a > 0 ? Theme.raised : Theme.navigation
                            radius: 4
                        }
                        Item {
                            visible: !line.modelData.clip
                            Layout.preferredWidth: 58
                            Layout.fillHeight: true
                            Icon {
                                anchors.centerIn: parent
                                name: line.modelData.icon || ""
                            }
                        }
                        Column {
                            Layout.fillWidth: true
                            Text {
                                width: parent.width
                                text: line.modelData.name || ""
                                color: Theme.text
                                elide: Text.ElideRight
                                font.family: Theme.font
                                font.pixelSize: 14
                            }
                            Text {
                                width: parent.width
                                visible: text.length > 0
                                text: line.modelData.sub || ""
                                color: Theme.muted
                                elide: Text.ElideRight
                                font.family: Theme.font
                                font.pixelSize: 13
                            }
                        }
                        Kbd {
                            text: line.modelData.keys || ""
                        }
                    }
                }
                HoverHandler {
                    enabled: !line.modelData.title
                    cursorShape: Qt.PointingHandCursor
                    onPointChanged: list.currentIndex = line.index
                }
                TapHandler {
                    onTapped: palette.pick(line.index)
                }
            }
            Text {
                visible: palette.rows.length === 0
                width: parent.width
                height: 74
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                text: "Rien pour « " + input.text + " »"
                color: Theme.secondary
                font.family: Theme.font
                font.pixelSize: 14
            }
        }
        Item {
            visible: palette.rows.length === 0
            Layout.preferredHeight: 62
        }
    }
}
