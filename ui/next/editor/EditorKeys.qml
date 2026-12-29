import QtQuick

// Keyboard of the editor. A focused text field keeps its own keys.
Item {
    id: keys
    required property var view
    readonly property var t: view.transport
    readonly property bool typing: window.activeFocusItem !== null && window.activeFocusItem.cursorPosition !== undefined
    readonly property bool ready: enabled && !typing && !view.dragging
    readonly property bool editing: ready && !view.foreign
    component Key: Shortcut {
        enabled: keys.ready
    }
    Key { sequence: "Space"; onActivated: keys.t.toggle() }
    Key { sequence: "S"; enabled: keys.editing; onActivated: keys.view.split() }
    Key { sequence: "Delete"; enabled: keys.editing; onActivated: keys.view.toggleKeep() }
    Key { sequence: "Z"; enabled: keys.editing; onActivated: keys.view.toggleFocus() }
    Key { sequence: "I"; enabled: keys.editing; onActivated: keys.view.edge("start") }
    Key { sequence: "O"; enabled: keys.editing; onActivated: keys.view.edge("end") }
    Key { sequence: "R"; onActivated: keys.view.toggleMarker() }
    Key { sequence: "N"; onActivated: keys.view.jumpMarker(1) }
    Key { sequence: "Shift+N"; onActivated: keys.view.jumpMarker(-1) }
    Key { sequence: "M"; onActivated: keys.view.muted = !keys.view.muted }
    Key { sequence: "F"; onActivated: window.setImmersive(!window.immersive) }
    Key { sequence: "Left"; onActivated: keys.t.step(-1) }
    Key { sequence: "Right"; onActivated: keys.t.step(1) }
    Key { sequence: "Shift+Left"; onActivated: keys.t.step(-5) }
    Key { sequence: "Shift+Right"; onActivated: keys.t.step(5) }
    Key { sequence: ","; onActivated: { keys.t.pause(); keys.t.step(-1 / 30); } }
    Key { sequence: "."; onActivated: { keys.t.pause(); keys.t.step(1 / 30); } }
    Key { sequences: [StandardKey.Undo]; enabled: keys.ready && appController.canUndo; onActivated: appController.undo() }
    Key { sequences: [StandardKey.Redo]; enabled: keys.ready && appController.canRedo; onActivated: appController.redo() }
    Key { sequences: [StandardKey.Copy]; onActivated: appController.copyShareable(appController.selected.path) }
    Key { sequence: "Ctrl+E"; onActivated: keys.view.shareRequested() }
    Key { sequence: "F2"; onActivated: keys.view.renameRequested() }
    Key { sequence: "Escape"; onActivated: window.immersive ? window.setImmersive(false) : keys.view.back() }
}
