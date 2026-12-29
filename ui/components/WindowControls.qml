import QtQuick
import QtQuick.Shapes
import "../theme"

// Minimize, maximize and close. Windows handles the pointer (see WindowFrame): this only draws the buttons.
Row {
    id: controls
    readonly property bool maximized: window.visibility === Window.Maximized
    readonly property color ink: window.active ? Theme.text : Theme.secondary
    Repeater {
        model: ["Réduire", controls.maximized ? "Restaurer" : "Agrandir", "Fermer"]
        Rectangle {
            id: button
            required property string modelData
            required property int index
            readonly property bool hovered: windowFrame.hovered === index + 1
            readonly property bool pressed: windowFrame.pressed === index + 1
            readonly property color tone: hovered && index === 2 ? "#ffffff" : hovered ? Theme.text : controls.ink
            width: windowFrame.buttonWidth
            height: controls.height
            color: !hovered ? "transparent" : index === 2 ? (pressed ? "#b3363b" : "#d9434a") : pressed ? Theme.surface : Theme.raised
            Accessible.role: Accessible.Button
            Accessible.name: modelData
            Accessible.onPressAction: windowFrame.run(index + 1)
            Item {
                width: 10
                height: 10
                x: Math.round((parent.width - width) / 2)
                y: Math.round((parent.height - height) / 2)
                Rectangle {
                    visible: button.index === 0
                    y: 5
                    width: 10
                    height: 1
                    color: button.tone
                }
                Rectangle { // the window behind, once maximized
                    visible: button.index === 1 && controls.maximized
                    x: 2
                    width: 8
                    height: 8
                    radius: 2
                    color: "transparent"
                    border.color: button.tone
                }
                Rectangle {
                    visible: button.index === 1
                    y: controls.maximized ? 2 : 0
                    width: controls.maximized ? 8 : 10
                    height: width
                    radius: 2
                    color: !controls.maximized ? "transparent" : button.hovered ? button.color : Theme.canvas
                    border.color: button.tone
                }
                Shape {
                    visible: button.index === 2
                    anchors.fill: parent
                    preferredRendererType: Shape.CurveRenderer
                    ShapePath {
                        strokeColor: button.tone
                        strokeWidth: 1.1
                        fillColor: "transparent"
                        capStyle: ShapePath.RoundCap
                        PathSvg {
                            path: "M0.5 0.5 9.5 9.5M9.5 0.5 0.5 9.5"
                        }
                    }
                }
            }
        }
    }
}
