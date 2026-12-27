import QtQuick

// Settings apply by themselves, a moment after the last change. A change that touches the capture waits until
// it is neither starting nor saving, so a clip in progress is never lost.
QtObject {
    id: draft
    property var pending: ({})
    readonly property var values: Object.assign({}, appController.config, pending)
    readonly property bool dirty: Object.keys(pending).length > 0
    readonly property bool busy: ["Initializing", "Saving", "Stopping"].indexOf(appController.state) >= 0
    signal refused
    function set(changes) {
        pending = Object.assign({}, pending, changes);
        delay.restart();
    }
    function flush() {
        if (!dirty || busy)
            return;
        delay.stop();
        const changes = pending;
        if (!appController.update(changes))
            refused(); // the reason has been announced; the fields go back to the saved values
        pending = {};
    }
    onBusyChanged: if (!busy && dirty)
        delay.restart()
    property Timer delay: Timer {
        interval: 600
        onTriggered: draft.flush()
    }
    Component.onDestruction: flush()
}
