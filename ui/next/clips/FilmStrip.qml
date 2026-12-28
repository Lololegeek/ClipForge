import QtQuick

// One frame of the 4 × 3 sheet made by ClipPreviews, at `position` (0 to 1) in the clip.
Item {
    id: film
    property string path: ""
    property real duration: 0
    property real position: 0
    property bool wanted: false
    property string sheet: ""
    readonly property bool ready: sheets.status === Image.Ready
    readonly property int frame: Math.max(0, Math.min(11, Math.floor(position * 12)))
    clip: true
    onWantedChanged: load()
    onPathChanged: {
        sheet = "";
        load();
    }
    Component.onCompleted: load()
    function load() {
        if (wanted && !sheet && path)
            sheet = appController.previews.strip(path, duration);
    }
    Connections {
        target: film.wanted && !film.sheet ? appController.previews : null
        function onStripReady(path, url) {
            if (path === film.path)
                film.sheet = url;
        }
    }
    Image {
        id: sheets
        source: film.sheet
        asynchronous: true
        width: film.width * 4
        height: film.height * 3
        x: -(film.frame % 4) * film.width
        y: -Math.floor(film.frame / 4) * film.height
    }
}
