import QtQuick
import "gallery"
import "editor"

// The crosshair page of both interfaces: the gallery, or the editor over it.
FocusScope {
    id: page
    objectName: "crosshairPage"
    property real sideMargin: 28
    property var editing: null
    Component.onCompleted: appController.refreshWindows()
    GalleryView {
        anchors.fill: parent
        visible: !page.editing
        sideMargin: page.sideMargin
        onOpened: design => page.editing = design
    }
    Loader {
        id: editor
        anchors.fill: parent
        focus: true
        active: !!page.editing
        sourceComponent: CrosshairEditor {
            objectName: "crosshairEditor"
            source: page.editing
            sideMargin: page.sideMargin
            onClosed: page.editing = null
        }
    }
}
