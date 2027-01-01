import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "theme"
import "components"
import "next/intro"
import "next/shell"
import "shared"
import "shared/files.js" as Files

ApplicationWindow {
    id: window
    width: 1320
    height: 840
    minimumWidth: 980
    minimumHeight: 680
    visible: false
    title: "ClipForge"
    color: Theme.canvas
    font.family: Theme.font
    font.pixelSize: 14
    palette.window: Theme.canvas
    palette.windowText: Theme.text
    palette.text: Theme.text
    palette.base: Theme.navigation
    palette.button: Theme.surface
    palette.buttonText: Theme.text
    palette.highlight: Theme.accent
    palette.highlightedText: Theme.canvas
    palette.placeholderText: Theme.secondary
    property int page: 0
    // Editor mode: false shows the clip to watch, true reveals the editing tools.
    property bool editorEditing: false
    // Fullscreen playback hides the sidebar, header and footer.
    property bool immersive: false
    property int visibilityBeforeImmersive: Window.Windowed
    function setImmersive(on) {
        if (on === immersive)
            return;
        if (on)
            visibilityBeforeImmersive = window.visibility;
        immersive = on;
        window.visibility = on ? Window.FullScreen : visibilityBeforeImmersive;
    }
    property var pageNames: ["Accueil", "Mes clips", "Capture", "Éditeur", "Jeux", "Paramètres", "Stats", "Viseur"]
    readonly property var pageOrder: [0, 1, 2, 3, 6, 4, 7, 5] // order of the classic sidebar
    function fileUrl(p) {
        return Files.toUrl(p);
    }
    // Maximized or full screen, the top of the window is outside the screen.
    header: Item {
        implicitHeight: windowFrame.inset
    }
    Binding {
        target: windowFrame
        property: "height"
        value: appController.config.newUi ? 52 : 34
    }
    WindowControls {
        anchors.right: parent.right
        height: windowFrame.height
        z: 2000 // over the full-window screens too
        visible: window.visibility !== Window.FullScreen
    }
    onClosing: function (close) {
        close.accepted = appController.quitting;
        if (appController.quitting)
            return;
        if (appController.config.closeToTray)
            window.hide();
        else
            appController.quit();
    }
    Connections {
        target: appController
        function onOpenEditor() {
            window.page = 3;
        }
    }
    // Everything between the title bar and the dialogs: the classic interface, or the new one when it is enabled.
    Loader {
        id: shell
        anchors.fill: parent
        focus: true
        source: appController.config.newUi ? "next/NextShell.qml" : "shell/ClassicShell.qml"
    }
    Binding {
        target: Theme
        property: "next"
        value: !!appController.config.newUi || intro.covering
    }
    Binding {
        target: Theme
        property: "motion"
        value: appController.animations
    }
    InterfaceSwitch {
        id: interfaceSwitch
        anchors.fill: parent
        z: 1100
        onChanged: on => {
            if (on)
                shell.item.welcome();
        }
    }
    function useNewInterface(on) {
        interfaceSwitch.run(on);
    }
    // Presentation of the new interface: by itself once after the update, then from Paramètres in both interfaces.
    property bool introAllowed: false // set by main.cpp, false in the test modes
    function presentNewInterface() {
        intro.start();
    }
    IntroHost {
        id: intro
        objectName: "intro"
        allowed: window.introAllowed
        onAccepted: window.useNewInterface(true)
        anchors.fill: parent
        z: 950
        clear: window.visible && window.visibility !== Window.Minimized && appController.config.onboarded && !updateDialog.visible && !slideshow.visible && !window.immersive
    }
    // Shown once on first launch.
    property bool onboardingDone: false
    Onboarding {
        anchors.fill: parent
        z: 1000
        visible: !appController.config.onboarded && !window.onboardingDone
        onVisibleChanged: if (visible)
            forceActiveFocus()
        onFinished: window.onboardingDone = true
    }
    // Update window: opens by itself once per version when an update is found, and again when it is ready.
    property string updateSeen: ""
    function previewUpdate() { // used by --screenshot with CF_UPDATE_DIALOG
        updateDialog.open();
    }
    function showUpdate() {
        if (appController.updateVersion.length)
            updateDialog.open();
    }
    function maybeShowUpdate() {
        const st = appController.updateState;
        if (st !== "available" && st !== "ready")
            return;
        const key = appController.updateVersion + ":" + st;
        if (window.updateSeen === key || (!appController.config.onboarded && !window.onboardingDone))
            return;
        window.updateSeen = key;
        updateDialog.open();
    }
    Connections {
        target: appController
        function onChanged() {
            window.maybeShowUpdate();
        }
    }
    PhonePanel {}
    UpdateDialog {
        id: updateDialog
    }
    // Clips played one after another, then a recap of the collection.
    function startSlideshow() {
        playClips(clipLibrary.playlist());
    }
    function playClips(list) {
        if (list.length)
            slideshow.start(list);
    }
    Slideshow {
        id: slideshow
        objectName: "slideshow"
        anchors.fill: parent
        z: 900
    }
}
