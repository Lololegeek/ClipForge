import QtQuick

// Decides when the presentation shows. It is only built while it is on screen.
Item {
    id: host
    property bool clear: false       // nothing else needs the window
    property bool allowed: false     // set by main.cpp: never during tests and screenshots
    readonly property bool active: stage.active
    readonly property bool covering: !!stage.item && stage.item.covering
    property bool wasOnboarded: false // new users have just met ClipForge: not on their first launch
    Component.onCompleted: wasOnboarded = !!appController.config.onboarded
    function start() {
        stage.active = true;
        appController.update({ newUiIntro: true });
    }
    signal accepted
    Timer {
        interval: 900
        running: host.allowed && host.clear && host.wasOnboarded && !host.active && !appController.config.newUi && !appController.config.newUiIntro
        onTriggered: host.start()
    }
    Loader {
        id: stage
        anchors.fill: parent
        active: false
        sourceComponent: Intro {
            onClosed: tryIt => {
                stage.active = false;
                if (tryIt)
                    host.accepted();
            }
        }
    }
}
