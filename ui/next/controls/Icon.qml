import QtQuick
import QtQuick.Shapes
import "../../theme"
import "icons.js" as Icons

Item {
    id: icon
    property string name: ""
    property color color: Theme.secondary
    property bool filled: false
    property real size: 18
    readonly property var glyph: Icons.PATHS[name] || ["", false, 1.7]
    implicitWidth: size
    implicitHeight: size
    Shape {
        width: 24
        height: 24
        scale: icon.size / 24
        transformOrigin: Item.TopLeft
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: icon.color
            strokeWidth: icon.glyph[2]
            fillColor: icon.filled || icon.glyph[1] ? icon.color : "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            PathSvg {
                path: icon.glyph[0]
            }
        }
    }
}
