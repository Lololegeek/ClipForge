import QtQuick

// Something to judge a crosshair against: a plain colour, squares, or a made-up place with light and dark areas.
Item {
    id: backdrop
    property string kind: "game"
    clip: true
    Rectangle {
        anchors.fill: parent
        visible: backdrop.kind !== "game"
        color: backdrop.kind === "light" ? "#e9eaee" : "#17171a"
    }
    Item {
        anchors.fill: parent
        visible: backdrop.kind === "game"
        Rectangle {
            width: parent.width
            height: parent.height * 0.56
            gradient: Gradient {
                GradientStop { position: 0; color: "#7fa9c9" }
                GradientStop { position: 1; color: "#d9e2df" }
            }
        }
        Rectangle {
            y: parent.height * 0.56
            width: parent.width
            height: parent.height * 0.44
            gradient: Gradient {
                GradientStop { position: 0; color: "#a08a6a" }
                GradientStop { position: 1; color: "#5e503e" }
            }
        }
        Rectangle { // wall in the light
            x: 0
            y: parent.height * 0.24
            width: parent.width * 0.33
            height: parent.height * 0.4
            color: "#c7ab82"
        }
        Rectangle { // its side in the shade
            x: parent.width * 0.33
            y: parent.height * 0.24
            width: parent.width * 0.09
            height: parent.height * 0.36
            color: "#6b5a47"
        }
        Rectangle { // way through
            x: parent.width * 0.1
            y: parent.height * 0.4
            width: parent.width * 0.09
            height: parent.height * 0.24
            color: "#2b2622"
        }
        Rectangle {
            x: parent.width * 0.66
            y: parent.height * 0.34
            width: parent.width * 0.34
            height: parent.height * 0.28
            color: "#4d6257"
        }
        Rectangle { // crate
            x: parent.width * 0.56
            y: parent.height * 0.52
            width: parent.width * 0.15
            height: parent.height * 0.2
            color: "#7c4f35"
            border.width: 3
            border.color: "#5d3a27"
        }
    }
}
