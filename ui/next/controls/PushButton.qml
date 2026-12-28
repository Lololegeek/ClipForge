import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../theme"

// Button of the new interface: optional icon, optional shortcut, icon alone when there is no text.
AbstractButton {
    id: control
    property string iconName: ""
    property bool iconFilled: false
    property real iconSize: 18
    property string shortcut: ""
    property string tip: ""
    property bool primary: false
    property bool quiet: false
    property bool danger: false
    property color tone: Theme.text
    readonly property color ink: primary ? Theme.primaryText : !enabled ? Theme.muted : danger ? Theme.danger : tone
    implicitHeight: 36
    implicitWidth: text.length ? row.implicitWidth + 26 : implicitHeight
    font.family: Theme.font
    font.pixelSize: 14
    font.weight: primary ? Font.DemiBold : Font.Normal
    hoverEnabled: true
    opacity: enabled ? 1 : 0.45
    Accessible.name: text.length ? text : tip
    HoverHandler {
        cursorShape: control.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
    }
    Tip {
        visible: control.tip.length > 0 && control.hovered && !control.pressed
        text: control.tip
    }
    contentItem: Item {
        implicitWidth: row.implicitWidth
        implicitHeight: row.implicitHeight
        RowLayout {
            id: row
            anchors.centerIn: parent
            spacing: 8
            Icon {
                visible: control.iconName.length > 0
                name: control.iconName
                size: control.iconSize
                filled: control.iconFilled
                color: control.ink
            }
            Text {
                visible: control.text.length > 0
                text: control.text
                font: control.font
                color: control.ink
            }
            Kbd {
                text: control.shortcut
                onLight: control.primary
            }
        }
    }
    background: Rectangle {
        radius: Theme.radiusSm
        color: control.primary ? (control.down ? Theme.primaryDown : control.hovered ? Theme.primaryHover : Theme.primary) : control.danger && control.hovered ? Theme.dangerSurface : control.down ? Theme.edge : control.hovered ? Theme.raised : control.quiet ? "transparent" : Theme.surface
        border.width: control.visualFocus ? 2 : 0
        border.color: Theme.accent
        Behavior on color {
            ColorAnimation {
                duration: Theme.time(120)
            }
        }
    }
}
