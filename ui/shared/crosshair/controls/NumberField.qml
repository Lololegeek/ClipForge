import QtQuick
import QtQuick.Controls
import "../../../theme"

// Whole number typed by hand or changed with the arrows and the wheel. The value stays with its owner.
TextField {
    id: field
    property int value: 0
    property int from: 0
    property int to: 100
    property string unit: ""
    signal edited(int value)
    implicitWidth: 58
    implicitHeight: 28
    padding: 0
    horizontalAlignment: Text.AlignHCenter
    verticalAlignment: Text.AlignVCenter
    selectByMouse: true
    text: value + (activeFocus ? "" : unit)
    color: Theme.text
    selectionColor: Theme.accent
    selectedTextColor: Theme.canvas
    font.family: Theme.font
    font.pixelSize: 13
    function move(step) {
        const next = Math.max(from, Math.min(to, value + step));
        if (next !== value)
            edited(next);
        text = Qt.binding(shown);
    }
    function shown() {
        return value + (activeFocus ? "" : unit);
    }
    function submit() {
        const typed = parseInt(text);
        if (!isNaN(typed))
            move(typed - value);
        text = Qt.binding(shown);
    }
    onEditingFinished: submit()
    onActiveFocusChanged: if (activeFocus)
        selectAll()
    Keys.onUpPressed: move(1)
    Keys.onDownPressed: move(-1)
    WheelHandler {
        enabled: field.activeFocus
        onWheel: event => field.move(event.angleDelta.y > 0 ? 1 : -1)
    }
    background: Rectangle {
        radius: 6
        color: field.hovered || field.activeFocus ? Theme.raised : Theme.surface
        border.width: field.activeFocus ? 2 : 0
        border.color: Theme.accent
    }
}
