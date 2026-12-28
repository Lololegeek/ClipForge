import QtQuick
import QtQuick.Controls
import "../../theme"
import "../controls"
import "../../components"
import "../controls/format.js" as Format

// A clip in the library. Moving the pointer over the picture browses the whole clip without opening it.
FocusScope {
    id: card
    required property var library
    required property int clipId
    property bool big: false
    readonly property var clip: library.byId[clipId] || ({})
    readonly property bool known: clip.id !== undefined
    readonly property bool picked: !!library.picked[clipId]
    readonly property bool picking: library.pickedIds.length > 0
    readonly property real footer: 50
    readonly property bool inside: hover.hovered
    property bool scrubbing: false
    property real position: 0
    signal opened(int clipId)
    signal menuRequested(int clipId, Item from)

    function activate(modifiers) {
        if (modifiers & Qt.ControlModifier || picking)
            library.toggle(clipId);
        else
            opened(clipId);
    }
    onInsideChanged: {
        if (inside)
            library.hot = clipId;
        else if (library.hot === clipId)
            library.hot = 0;
        settle.stop();
        if (!inside)
            scrubbing = false;
    }
    HoverHandler {
        id: hover
        onPointChanged: {
            const at = card.mapToItem(thumb, point.position.x, point.position.y);
            const over = hovered && at.y >= 0 && at.y < thumb.height && at.x >= 0 && at.x < thumb.width;
            card.position = Math.max(0, Math.min(0.999, at.x / Math.max(1, thumb.width)));
            if (!over) {
                settle.stop();
                card.scrubbing = false;
            } else if (!card.scrubbing && !settle.running) {
                settle.start();
            }
        }
    }
    // Crossing the grid must not start a decoder for every card on the way.
    Timer {
        id: settle
        interval: 140
        onTriggered: card.scrubbing = !card.clip.missing
    }
    Rectangle { // selection, ruler highlight or keyboard focus
        visible: card.picked || card.library.hot === card.clipId && !card.inside || open.visualFocus
        anchors.fill: thumb
        anchors.margins: -4
        radius: Theme.radiusSm + 4
        color: "transparent"
        border.width: 2
        border.color: card.picked || open.visualFocus ? Theme.accent : Theme.text
    }
    ClipThumb {
        id: thumb
        width: parent.width
        height: parent.height - card.footer
        source: card.clip.thumbnail || ""
        missing: !!card.clip.missing
        FilmStrip {
            anchors.fill: parent
            path: card.clip.path || ""
            duration: card.clip.duration || 0
            wanted: card.scrubbing
            position: card.position
            visible: card.scrubbing && ready
        }
        Rectangle {
            visible: card.scrubbing
            anchors.bottom: parent.bottom
            width: parent.width
            height: 3
            color: "#80000000"
            Rectangle {
                width: parent.width * card.position
                height: parent.height
                color: Theme.accent
            }
            Repeater {
                model: card.scrubbing ? card.clip.markers : []
                Rectangle {
                    required property real modelData
                    x: modelData / Math.max(0.1, card.clip.duration) * parent.width - 1
                    y: -3
                    width: 2
                    height: 6
                    color: Theme.text
                }
            }
            KillTicks {
                y: -5
                width: parent.width
                height: 8
                thickness: 3
                kills: card.scrubbing ? card.clip.kills : []
                duration: card.clip.duration || 1
            }
        }
        KillBadge {
            anchors.left: parent.left
            anchors.bottom: parent.bottom
            anchors.margins: 8
            count: card.known ? card.clip.kills.length : 0
        }
        Rectangle {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 8
            width: length.implicitWidth + 14
            height: 24
            radius: 5
            color: "#d10c0c0e"
            Text {
                id: length
                anchors.centerIn: parent
                text: Theme.duration(card.scrubbing ? card.position * card.clip.duration : card.clip.duration)
                color: Theme.text
                font.family: Theme.font
                font.pixelSize: 13
                font.weight: Font.Medium
            }
        }
    }
    AbstractButton {
        id: open
        anchors.fill: thumb
        focus: true
        Accessible.name: "Ouvrir " + (card.clip.name || "")
        onClicked: card.activate(lastModifiers)
        property int lastModifiers: Qt.NoModifier
        HoverHandler {
            cursorShape: Qt.PointingHandCursor
        }
        TapHandler {
            acceptedButtons: Qt.LeftButton
            gesturePolicy: TapHandler.DragThreshold
            onPressedChanged: if (pressed)
                open.lastModifiers = point.modifiers
        }
        Keys.onReturnPressed: card.activate(Qt.NoModifier)
        Keys.onMenuPressed: card.menuRequested(card.clipId, open)
    }
    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: card.menuRequested(card.clipId, null)
    }
    OverButton {
        x: 8
        y: 8
        visible: card.inside || card.picking || activeFocus
        checkbox: true
        on: card.picked
        label: "Sélectionner"
        onClicked: card.library.toggle(card.clipId)
    }
    OverButton {
        x: thumb.width - width - 8
        y: 8
        visible: card.inside || on || activeFocus
        iconName: "star"
        on: !!card.clip.favorite
        label: on ? "Retirer des favoris" : "Ajouter aux favoris"
        onClicked: clipLibrary.favorite(card.clipId, !on)
    }
    Column {
        anchors.top: thumb.bottom
        anchors.topMargin: 9
        anchors.left: parent.left
        anchors.right: more.left
        spacing: 2
        Text {
            width: parent.width
            text: card.clip.name || ""
            color: card.clip.missing ? Theme.danger : Theme.text
            elide: Text.ElideRight
            font.family: Theme.font
            font.pixelSize: card.big ? 16 : 14
            font.weight: Font.Medium
        }
        Text {
            width: parent.width
            text: {
                const c = card.clip, l = card.library;
                if (!card.known)
                    return "";
                if (c.missing)
                    return "Fichier déplacé ou supprimé";
                return [l.bySession ? Format.hour(c.created) : Format.day(c.created) + " " + Format.hour(c.created), l.bySession || l.game !== "*" ? "" : c.game, Theme.size(c.size), c.tags].filter(t => t).join(" · ");
            }
            color: Theme.muted
            elide: Text.ElideRight
            font.family: Theme.font
            font.pixelSize: 13
        }
    }
    PushButton {
        id: more
        anchors.top: thumb.bottom
        anchors.topMargin: 7
        anchors.right: parent.right
        implicitHeight: 32
        quiet: true
        iconName: "more"
        tone: hovered ? Theme.text : Theme.muted
        Accessible.name: "Actions pour " + (card.clip.name || "")
        onClicked: card.menuRequested(card.clipId, more)
    }
}
