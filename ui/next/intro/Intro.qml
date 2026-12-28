import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../theme"
import "../controls"
import "scenes.js" as Scenes

// Animated presentation of the new interface. The backdrop closes over the window before anything is drawn on
// it, so the palette can change underneath without being seen.
FocusScope {
    id: intro
    signal closed(bool tryIt)
    property int index: 0
    property real t: 0
    property bool paused: false
    property bool leaving: false
    readonly property bool covering: backdrop.opacity === 1
    readonly property bool already: !!appController.config.newUi
    readonly property var scenes: Scenes.LIST
    readonly property bool last: index === scenes.length - 1
    property var shots: []
    focus: true

    Component.onCompleted: {
        shots = clipLibrary.browse("", "*", false).filter(c => c.thumbnail && !c.missing).slice(0, 12).map(c => c.thumbnail);
        forceActiveFocus();
        enter.start();
    }
    function show(i) {
        if (i < 0 || i >= scenes.length || leaving)
            return;
        run.stop();
        console.info("intro: scene", i + 1); // the last line of the log says where a freeze happened
        index = i;
        t = Theme.motion ? 0 : 1; // without animations each scene shows its result
        if (Theme.motion && !paused)
            run.start();
    }
    function next() {
        last ? show(index) : show(index + 1);
    }
    function togglePause() {
        if (!Theme.motion)
            return;
        paused = !paused;
        paused ? run.pause() : run.running ? run.resume() : run.start();
    }
    function close(tryIt) {
        if (leaving)
            return;
        leaving = true;
        console.info("intro: closing, try it:", tryIt);
        run.stop();
        exit.tryIt = tryIt;
        exit.start();
    }
    Keys.onPressed: event => {
        const act = { [Qt.Key_Right]: () => show(index + 1), [Qt.Key_Left]: () => show(index - 1), [Qt.Key_Space]: togglePause, [Qt.Key_Escape]: () => close(false), [Qt.Key_Return]: () => close(!already) }[event.key];
        if (act)
            act();
        event.accepted = event.key !== Qt.Key_Tab && event.key !== Qt.Key_Backtab;
    }
    NumberAnimation {
        id: run
        target: intro
        property: "t"
        to: 1
        duration: intro.scenes[intro.index].life
        onFinished: if (!intro.last)
            rest.restart()
    }
    Timer {
        id: rest
        interval: 700
        onTriggered: if (!intro.paused && intro.t === 1)
            intro.show(intro.index + 1)
    }
    onIndexChanged: rest.stop()

    SequentialAnimation {
        id: enter
        NumberAnimation { target: backdrop; property: "opacity"; from: 0; to: 1; duration: Theme.time(260); easing.type: Easing.OutCubic }
        ScriptAction { script: intro.show(0) }
        ParallelAnimation {
            NumberAnimation { target: page; property: "opacity"; from: 0; to: 1; duration: Theme.time(320) }
            NumberAnimation { target: page; property: "scale"; from: Theme.motion ? 0.965 : 1; to: 1; duration: Theme.time(520); easing.type: Easing.OutCubic }
        }
    }
    SequentialAnimation {
        id: exit
        property bool tryIt: false
        NumberAnimation { target: page; property: "opacity"; to: 0; duration: Theme.time(170) }
        // Accepting goes on behind the veil of the interface change: the backdrop stays until then.
        NumberAnimation { target: backdrop; property: "opacity"; to: exit.tryIt ? 1 : 0; duration: Theme.time(220) }
        ScriptAction { script: intro.closed(exit.tryIt) }
    }

    Rectangle {
        id: backdrop
        anchors.fill: parent
        color: "#0c0c0e"
        opacity: 0
        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            onWheel: wheel => wheel.accepted = true
        }
    }
    ColumnLayout {
        id: page
        anchors.fill: parent
        anchors.margins: 22
        anchors.leftMargin: 40
        anchors.rightMargin: 40
        spacing: 0
        opacity: 0
        enabled: !intro.leaving
        IntroSteps {
            Layout.fillWidth: true
            count: intro.scenes.length
            current: intro.index
            progress: intro.t
            onPicked: i => intro.show(i)
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 16
            Layout.bottomMargin: 18
            spacing: 6
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4
                Text {
                    Layout.fillWidth: true
                    text: intro.scenes[intro.index].title
                    color: Theme.text
                    wrapMode: Text.Wrap
                    font.family: Theme.font
                    font.pixelSize: 32
                    font.weight: Font.DemiBold
                    font.letterSpacing: -0.4
                }
                Text {
                    Layout.fillWidth: true
                    text: intro.scenes[intro.index].text
                    color: Theme.secondary
                    wrapMode: Text.Wrap
                    font.family: Theme.font
                    font.pixelSize: 17
                }
            }
            PushButton {
                quiet: true
                iconName: "back"
                tip: "Précédent (←)"
                enabled: intro.index > 0
                focusPolicy: Qt.TabFocus
                onClicked: intro.show(intro.index - 1)
            }
            PushButton {
                visible: Theme.motion
                quiet: true
                iconName: intro.paused ? "play" : "pause"
                tip: intro.paused ? "Reprendre (Espace)" : "Pause (Espace)"
                focusPolicy: Qt.TabFocus
                onClicked: intro.togglePause()
            }
            PushButton {
                quiet: true
                iconName: "next"
                tip: "Suivant (→)"
                enabled: !intro.last
                focusPolicy: Qt.TabFocus
                onClicked: intro.show(intro.index + 1)
            }
        }
        Loader {
            id: stage
            Layout.fillWidth: true
            Layout.fillHeight: true
            source: intro.scenes[intro.index].file
            onLoaded: {
                item.t = Qt.binding(() => intro.t);
                item.shots = Qt.binding(() => intro.shots);
                arrive.restart();
            }
            NumberAnimation {
                id: arrive
                target: stage
                property: "opacity"
                from: 0
                to: 1
                duration: Theme.time(260)
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 20
            spacing: 8
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 3
                Text {
                    Layout.fillWidth: true
                    text: intro.already ? "Tu utilises déjà la nouvelle interface" : "Veux-tu tester la nouvelle interface ?"
                    color: Theme.text
                    wrapMode: Text.Wrap
                    font.family: Theme.font
                    font.pixelSize: 19
                    font.weight: Font.DemiBold
                }
                Text {
                    Layout.fillWidth: true
                    text: "Tu peux revenir à l'ancienne à tout moment dans Paramètres. Tes clips et tes réglages ne changent pas."
                    color: Theme.muted
                    wrapMode: Text.Wrap
                    font.family: Theme.font
                    font.pixelSize: 14
                }
            }
            PushButton {
                visible: !intro.already
                implicitHeight: 46
                quiet: true
                text: "Plus tard"
                onClicked: intro.close(false)
            }
            PushButton {
                implicitHeight: 46
                primary: true
                text: intro.already ? "Fermer" : "Essayer maintenant"
                onClicked: intro.close(!intro.already)
            }
        }
    }
}
