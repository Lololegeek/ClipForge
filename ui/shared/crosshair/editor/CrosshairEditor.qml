import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../../theme"

// A crosshair made of shapes: the result on the left, the shapes and their values on the right.
FocusScope {
    id: editor
    property var source: null // crosshair to open
    property real sideMargin: 28
    readonly property alias draft: work
    signal closed
    focus: true
    CrosshairDraft {
        id: work
    }
    Component.onCompleted: work.open(source)
    Shortcut {
        sequences: [StandardKey.Undo]
        onActivated: work.undo()
    }
    Shortcut {
        sequences: [StandardKey.Redo, "Ctrl+Shift+Z"]
        onActivated: work.redo()
    }
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: editor.sideMargin
        spacing: 16
        EditorBar {
            Layout.fillWidth: true
            draft: work
            onClosed: editor.closed()
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 18
            CrosshairStage {
                Layout.fillWidth: true
                Layout.fillHeight: true
                draft: work
            }
            Rectangle {
                Layout.preferredWidth: 330
                Layout.maximumWidth: 330
                Layout.fillHeight: true
                radius: 12
                color: Theme.navigation
                Flickable {
                    anchors.fill: parent
                    anchors.topMargin: 4
                    anchors.bottomMargin: 4
                    contentHeight: side.implicitHeight + 16
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar {}
                    ColumnLayout {
                        id: side
                        x: 16
                        width: parent.width - 32
                        spacing: 0
                        LayerList {
                            draft: work
                        }
                        LayerInspector {
                            Layout.fillWidth: true
                            draft: work
                        }
                    }
                }
            }
        }
    }
}
