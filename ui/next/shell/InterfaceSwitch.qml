import QtQuick
import "../../theme"

// Changes the interface behind a short fade, so the window never shows a half-built page.
Rectangle {
    id: veil
    property bool wanted: false
    signal changed(bool on)
    visible: opacity > 0
    opacity: 0
    color: Theme.canvas
    function run(on) {
        if (!!appController.config.newUi === on || change.running)
            return;
        console.info("interface: switching to", on ? "new" : "classic");
        wanted = on;
        change.start();
    }
    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
    }
    SequentialAnimation {
        id: change
        NumberAnimation { target: veil; property: "opacity"; to: 1; duration: Theme.time(160) }
        ScriptAction { script: appController.update({ newUi: veil.wanted, newUiIntro: true }) }
        PauseAnimation { duration: Theme.time(120) }
        NumberAnimation { target: veil; property: "opacity"; to: 0; duration: Theme.time(260); easing.type: Easing.OutCubic }
        ScriptAction { script: { console.info("interface: switched"); veil.changed(veil.wanted); } }
    }
}
