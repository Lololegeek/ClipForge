import QtQuick
import QtQuick.Shapes
import "motion.js" as Motion

// Mouse pointer of the demonstrations. pressed: draws the ring of a click.
Item {
    id: cursor
    property real click: 0 // 0 to 1, progress of the ring
    width: 24
    height: 24
    z: 50
    Rectangle {
        visible: cursor.click > 0 && cursor.click < 1
        x: -width / 2
        y: -height / 2
        width: 14 + 40 * Motion.part(cursor.click, 0, 1)
        height: width
        radius: width / 2
        color: "transparent"
        border.width: 2
        border.color: "#8c8cff"
        opacity: 1 - cursor.click
    }
    Shape {
        width: 24
        height: 24
        scale: cursor.click > 0 && cursor.click < 0.4 ? 0.88 : 1
        transformOrigin: Item.TopLeft
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: "#0c0c0e"
            strokeWidth: 1.6
            fillColor: "#ffffff"
            joinStyle: ShapePath.RoundJoin
            PathSvg {
                path: "M1 1v18l4.8-4.4 3.2 7.2 3.4-1.5-3.2-7H16z"
            }
        }
    }
}
