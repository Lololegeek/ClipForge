import QtQuick
import QtQuick.Controls
import "../../theme"

// Panel that opens under the button it belongs to, kept inside the window.
Popup {
    id: pop
    property Item anchor: null
    parent: Overlay.overlay
    padding: 16
    focus: true
    margins: 10
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    function toggleFrom(item) {
        if (opened)
            return close();
        anchor = item;
        place();
        open();
    }
    function place() {
        if (!anchor || !parent)
            return;
        const at = anchor.mapToItem(parent, 0, 0);
        x = Math.round(Math.max(10, Math.min(at.x + anchor.width - width, parent.width - width - 10)));
        y = Math.round(at.y + anchor.height + 6);
    }
    onWidthChanged: place()
    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.time(120) }
        NumberAnimation { property: "scale"; from: Theme.motion ? 0.98 : 1; to: 1; duration: Theme.time(140); easing.type: Easing.OutCubic }
    }
    exit: Transition {
        NumberAnimation { property: "opacity"; from: 1; to: 0; duration: Theme.time(80) }
    }
    background: Rectangle {
        radius: 12
        color: Theme.navigation
        border.color: Theme.edge
    }
}
