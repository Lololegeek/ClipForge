import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme"
import "../components"
import "../next/controls"
import "../next/controls/format.js" as Format
import "captions.js" as Captions

// Texts of the montage: the list, then what can be changed on the selected one.
ColumnLayout {
    id: editor
    property real at: 0          // seconds in the source, where a new text starts
    property real duration: 0
    property int current: -1
    readonly property var captions: appController.captions
    readonly property var row: captions[current] || null
    signal seekRequested(real seconds)
    spacing: 9
    onCaptionsChanged: if (current >= captions.length)
        current = -1

    // undoable: false for the following steps of one gesture
    function change(values, undoable) {
        return row && appController.setCaptions(Captions.changed(captions, current, values), undoable !== false);
    }
    function add() {
        const from = Math.max(0, Math.min(at, duration - 1)), last = captions[captions.length - 1];
        const look = last ? { y: last.y, size: last.size, style: last.style } : {};
        if (!appController.setCaptions(captions.concat([Object.assign({ text: "Ton texte", from: from, to: Math.min(duration, from + 3) }, look)])))
            return;
        current = captions.length - 1;
        input.forceActiveFocus();
        input.selectAll();
    }
    function remove() {
        const gone = current;
        current = -1;
        appController.setCaptions(captions.filter((c, i) => i !== gone));
    }

    SubtitleCard {
        Layout.fillWidth: true
        enabled: editor.duration > 0.2
        onStarted: editor.current = -1 // the list is about to change
    }
    // Subtitles can be many: the list scrolls by itself past a few rows.
    ListView {
        id: rows
        visible: count > 0
        Layout.fillWidth: true
        Layout.preferredHeight: Math.min(contentHeight, 6.5 * 43)
        clip: true
        spacing: 9
        boundsBehavior: Flickable.StopAtBounds
        interactive: contentHeight > height
        model: editor.captions.length
        currentIndex: editor.current
        highlightFollowsCurrentItem: false
        onCurrentIndexChanged: if (currentIndex >= 0)
            positionViewAtIndex(currentIndex, ListView.Contain)
        ScrollBar.vertical: ScrollBar {
            policy: rows.interactive ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff
        }
        delegate: AbstractButton {
            id: line
            required property int index
            readonly property var caption: editor.captions[index] || ({})
            readonly property bool current: editor.current === index
            width: ListView.view.width
            implicitHeight: 34
            hoverEnabled: true
            Accessible.name: "Texte : " + (caption.text || "vide")
            onClicked: {
                editor.current = current ? -1 : index;
                if (editor.at < caption.from || editor.at >= caption.to)
                    editor.seekRequested(caption.from + 0.02);
            }
            HoverHandler {
                cursorShape: Qt.PointingHandCursor
            }
            contentItem: RowLayout {
                spacing: 8
                Text {
                    Layout.leftMargin: 10
                    text: Format.clock(line.caption.from || 0)
                    color: Theme.secondary
                    font.family: Theme.font
                    font.pixelSize: 13
                }
                Text {
                    Layout.fillWidth: true
                    Layout.rightMargin: 10
                    text: (line.caption.text || "").replace(/\n/g, " ") || "Texte vide"
                    color: Theme.text
                    elide: Text.ElideRight
                    font.family: Theme.font
                    font.pixelSize: 14
                }
            }
            background: Rectangle {
                radius: 6
                color: line.current ? Theme.accentSurface : line.hovered ? Theme.raised : Theme.surface
                border.width: line.visualFocus ? 2 : 0
                border.color: Theme.accent
            }
        }
    }
    ColumnLayout {
        visible: !!editor.row
        Layout.fillWidth: true
        spacing: 9
        TextArea {
            id: input
            Layout.fillWidth: true
            Layout.preferredHeight: Math.max(58, implicitHeight)
            property bool fresh: true // the next letter opens a new undo step
            placeholderText: "Texte à afficher"
            placeholderTextColor: Theme.secondary
            color: Theme.text
            selectionColor: Theme.accent
            selectedTextColor: Theme.canvas
            wrapMode: TextArea.Wrap
            leftPadding: 10
            rightPadding: 10
            topPadding: 8
            bottomPadding: 8
            font.family: Theme.font
            font.pixelSize: 14
            Accessible.name: "Texte à afficher"
            readonly property string saved: editor.row ? editor.row.text : ""
            onSavedChanged: if (text !== saved)
                text = saved
            onActiveFocusChanged: fresh = true
            onTextChanged: {
                if (!editor.row || text === saved || !activeFocus)
                    return;
                editor.change({ text: text }, fresh);
                fresh = false;
            }
            Keys.onEscapePressed: focus = false
            background: Rectangle {
                radius: Theme.radiusSm
                color: Theme.canvas
                border.width: input.activeFocus ? 2 : 1
                border.color: input.activeFocus ? Theme.accent : Theme.line
            }
        }
        Segmented {
            Layout.fillWidth: true
            fill: true
            color: Theme.canvas
            rows: [{ value: 0, name: "Contour" }, { value: 1, name: "Bandeau" }, { value: 2, name: "Jaune" }]
            value: editor.row ? editor.row.style : 0
            onPicked: v => editor.change({ style: v })
        }
        RowLayout {
            Layout.fillWidth: true
            Text {
                text: "Taille"
                color: Theme.secondary
                font.family: Theme.font
                font.pixelSize: 13
            }
            CSlider {
                id: size
                Layout.fillWidth: true
                from: 0.03
                to: 0.14
                value: editor.row ? editor.row.size : 0.06
                Accessible.name: "Taille du texte"
                property bool moving: false
                onPressedChanged: moving = false
                onMoved: {
                    editor.change({ size: value }, !moving);
                    moving = true;
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            PushButton {
                implicitHeight: 32
                text: "Début ici"
                tip: "Le texte apparaît à la tête de lecture"
                enabled: !!editor.row && editor.at < editor.row.to - 0.1
                onClicked: editor.change({ from: editor.at })
            }
            PushButton {
                implicitHeight: 32
                text: "Fin ici"
                tip: "Le texte disparaît à la tête de lecture"
                enabled: !!editor.row && editor.at > editor.row.from + 0.1
                onClicked: editor.change({ to: editor.at })
            }
            Item {
                Layout.fillWidth: true
            }
            PushButton {
                implicitHeight: 32
                quiet: true
                iconName: "trash"
                tip: "Supprimer ce texte"
                onClicked: editor.remove()
            }
        }
    }
    PushButton {
        Layout.fillWidth: true
        iconName: "plus"
        text: "Ajouter un texte"
        enabled: editor.duration > 0.2
        onClicked: editor.add()
    }
    Text {
        visible: editor.captions.length > 0
        Layout.fillWidth: true
        text: editor.row && editor.row.spoken ? "Le style, la taille et la hauteur changent tous les sous-titres." : "Glisse le texte sur la vidéo pour le monter ou le descendre."
        color: Theme.secondary
        wrapMode: Text.Wrap
        font.family: Theme.font
        font.pixelSize: 13
    }
}
