import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../theme"
import "../../components"
import "../controls"
import "../controls/format.js" as Format
import "catalog.js" as Catalog

// Settings by section, applied as they change.
FocusScope {
    id: settings
    property string wanted: ""  // setting to show and point at
    property string section: "capture"
    readonly property alias draft: draft
    // Must not read the values: the rows would be made again at each change, under the pointer.
    readonly property var sections: {
        const q = Format.fold(filter.text.trim());
        if (!q)
            return Catalog.SECTIONS.filter(s => s.id === section);
        return Catalog.SECTIONS.map(s => ({ id: s.id, name: s.name, rows: s.rows.filter(r => Format.fold(r.label + " " + s.name).includes(q)) })).filter(s => s.rows.length);
    }
    function filled(section) {
        return section.rows.some(r => Catalog.shown(r, draft.values));
    }
    SettingsDraft {
        id: draft
    }
    Component.onCompleted: {
        appController.refreshWindows();
        if (wanted) {
            section = Catalog.sectionOf(wanted);
            pointAt.start();
        }
    }
    Timer {
        id: pointAt
        interval: 60
        onTriggered: {
            const find = item => {
                for (const c of item.children) {
                    if (c.row && c.row.key === settings.wanted && c.flash)
                        return c;
                    const inside = find(c);
                    if (inside)
                        return inside;
                }
                return null;
            };
            const row = find(column);
            if (!row)
                return;
            scroller.contentY = Math.max(0, Math.min(scroller.contentHeight - scroller.height, row.mapToItem(column, 0, 0).y - scroller.height / 3));
            row.flash();
        }
    }

    // ----- Lists read from the PC -----
    function optionsOf(row) {
        const c = draft.values;
        switch (row.options) {
        case "targets": {
            const kind = c.mode === "game" ? "window" : c.mode;
            const list = appController.targets.filter(t => t.mode === kind);
            if (c.mode === "game")
                list.unshift({ name: "Jeu en plein écran (détection automatique)", value: "" });
            else if (!list.some(t => t.value === c.target))
                list.unshift({ name: c.mode === "display" ? "Écran principal" : "Choisis une fenêtre", value: c.target });
            return list;
        }
        case "applications": {
            const list = appController.targets.filter(t => t.mode === "window");
            if (c.mode !== "display")
                list.unshift({ name: "Celle qui est capturée", value: "" });
            else if (!list.some(t => t.value === c.audioTarget))
                list.unshift({ name: "Choisis une application", value: c.audioTarget });
            return list;
        }
        case "microphones":
            return [{ name: "Désactivé", value: "disabled" }, { name: "Micro par défaut de Windows", value: "default" }].concat(appController.microphones.filter(m => m.value !== "default"));
        case "codecs":
            return [["h264", "H.264"], ["hevc", "HEVC"], ["av1", "AV1"]].map(x => ({ value: x[0], name: x[1], available: x[0] === "h264" || appController.encoders.some(e => e.codec === x[0]) }));
        case "encoders":
            return [{ name: "Automatique", value: "auto" }].concat(appController.encoders.filter(e => e.codec === c.codec).map(e => ({ name: e.name, value: e.id })));
        }
        return row.options;
    }
    function valueOf(row) {
        if (row.key === "autostart")
            return appController.autostart;
        return row.get ? row.get(draft.values) : draft.values[row.key];
    }
    function change(row, value) {
        const c = draft.values;
        if (row.key === "autostart")
            return appController.setAutostart(value);
        if (row.key === "newUi") {
            draft.flush();
            return window.useNewInterface(value);
        }
        if (row.key === "audio") {
            const out = { audio: value };
            if (value === "process" && c.mode === "display" && !c.audioTarget) { // an application is required
                const first = appController.targets.find(t => t.mode === "window");
                if (!first)
                    return appController.refreshWindows();
                out.audioTarget = first.value;
            }
            return draft.set(out);
        }
        draft.set(row.set ? row.set(value, c) : { [row.key]: value });
    }

    // ----- Buttons -----
    readonly property string updateState: appController.updateState
    readonly property bool updateFound: ["available", "ready", "downloading"].indexOf(updateState) >= 0
    function labelOf(action) {
        if (action.id !== "update")
            return action.name;
        return updateState === "checking" ? "Recherche en cours" : updateFound ? "Voir la version " + appController.updateVersion : action.name;
    }
    function canRun(id) {
        return id === "update" ? updateState !== "checking" : id === "folder" || id === "import" ? !draft.busy : true;
    }
    function run(id) {
        draft.flush();
        ({
                folder: () => appController.chooseClipsFolder(),
                openFolder: () => appController.reveal(""),
                cleanup: () => appController.cleanupNow(),
                intro: () => window.presentNewInterface(),
                update: () => updateFound ? window.showUpdate() : appController.checkForUpdates(),
                "import": () => appController.configurationFile(true),
                "export": () => appController.configurationFile(false),
                report: () => appController.createDiagnosticReport()
            })[id]();
    }

    RowLayout {
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        width: Math.min(parent.width - 56, 988)
        spacing: 52
        ColumnLayout {
            Layout.preferredWidth: 216
            Layout.maximumWidth: 216
            Layout.alignment: Qt.AlignTop
            Layout.topMargin: 28
            spacing: 2
            Text {
                text: "Paramètres"
                color: Theme.text
                font.family: Theme.font
                font.pixelSize: 24
                font.weight: Font.DemiBold
            }
            CField {
                id: filter
                Layout.fillWidth: true
                Layout.topMargin: 14
                Layout.bottomMargin: 10
                implicitHeight: 36
                placeholderText: "Chercher un réglage"
                Keys.onEscapePressed: text = ""
            }
            Repeater {
                model: Catalog.SECTIONS
                AbstractButton {
                    id: entry
                    required property var modelData
                    readonly property bool current: !filter.text.trim() && settings.section === modelData.id
                    Layout.fillWidth: true
                    implicitHeight: 36
                    hoverEnabled: true
                    Accessible.name: modelData.name
                    onClicked: {
                        filter.text = "";
                        settings.section = modelData.id;
                        scroller.contentY = 0;
                    }
                    HoverHandler {
                        cursorShape: Qt.PointingHandCursor
                    }
                    contentItem: Text {
                        leftPadding: 12
                        text: entry.modelData.name
                        verticalAlignment: Text.AlignVCenter
                        color: entry.current || entry.hovered ? Theme.text : Theme.secondary
                        font.family: Theme.font
                        font.pixelSize: 14
                        font.weight: entry.current ? Font.DemiBold : Font.Normal
                    }
                    background: Rectangle {
                        radius: Theme.radiusSm
                        color: entry.current ? Theme.surface : entry.hovered ? Theme.navigation : "transparent"
                        border.width: entry.visualFocus ? 2 : 0
                        border.color: Theme.accent
                    }
                }
            }
        }
        Flickable {
            id: scroller
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentHeight: column.implicitHeight + 70
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}
            ColumnLayout {
                id: column
                x: 14
                y: 28
                width: parent.width - 34
                spacing: 26
                Repeater {
                    model: settings.sections
                    ColumnLayout {
                        id: block
                        required property var modelData
                        visible: settings.filled(modelData)
                        Layout.fillWidth: true
                        spacing: 0
                        Text {
                            Layout.topMargin: 5
                            Layout.bottomMargin: 12
                            text: block.modelData.name
                            color: Theme.text
                            font.family: Theme.font
                            font.pixelSize: 18
                            font.weight: Font.DemiBold
                        }
                        Text {
                            visible: block.modelData.id === "storage"
                            Layout.bottomMargin: 14
                            readonly property var totals: clipLibrary.totals()
                            text: Format.plural(totals.count, "clip") + ", " + (totals.bytes ? Theme.size(totals.bytes) : "0 Mo") + (appController.metrics.diskGB ? ". Il reste " + Math.round(appController.metrics.diskGB) + " Go sur le disque." : ".")
                            color: Theme.secondary
                            font.family: Theme.font
                            font.pixelSize: 14
                        }
                        Repeater {
                            model: block.modelData.rows
                            SettingRow {
                                required property var modelData
                                Layout.fillWidth: true
                                visible: Catalog.shown(modelData, draft.values)
                                row: modelData
                                page: settings
                            }
                        }
                    }
                }
                Text {
                    visible: !settings.sections.some(settings.filled)
                    text: "Aucun réglage pour « " + filter.text.trim() + " »"
                    color: Theme.secondary
                    font.family: Theme.font
                    font.pixelSize: 14
                }
                Text {
                    visible: draft.dirty && draft.busy
                    text: "Appliqué dès que la capture est disponible."
                    color: Theme.muted
                    font.family: Theme.font
                    font.pixelSize: 13
                }
            }
        }
    }
}
