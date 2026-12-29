import QtQuick
import "../shared"

StatsView {
    sideMargin: 0
    onOpened: id => {
        window.editorEditing = false;
        appController.openClipId(id);
    }
}
