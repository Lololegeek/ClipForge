import QtQuick
import QtQuick.Layouts
import "../../../theme"
import "../../../components"
import "../shapes.js" as Shapes

// Ready colours, a square of shades, a bar of hues and the code of the colour.
ColumnLayout {
    id: picker
    property color value: "white"
    signal picked(string color)
    // Kept apart from the colour: black and greys have no hue, and the cursor must not jump there.
    property real hue: 0
    property real tint: 0  // saturation
    property real light: 1 // value
    property string sent: ""
    function follow() {
        if (String(value) === sent)
            return;
        if (value.hsvHue >= 0)
            hue = value.hsvHue;
        tint = value.hsvSaturation;
        light = value.hsvValue;
    }
    function send() {
        sent = String(Qt.hsva(hue, tint, light, 1));
        picked(sent);
    }
    onValueChanged: follow()
    Component.onCompleted: follow()
    spacing: 12
    GridLayout {
        columns: 5
        rowSpacing: 6
        columnSpacing: 6
        Repeater {
            model: Shapes.COLORS
            Rectangle {
                required property string modelData
                Layout.preferredWidth: 38
                Layout.preferredHeight: 26
                radius: 6
                color: modelData
                border.width: String(picker.value) === modelData ? 2 : 1
                border.color: String(picker.value) === modelData ? Theme.accent : Theme.edge
                HoverHandler {
                    cursorShape: Qt.PointingHandCursor
                }
                TapHandler {
                    onTapped: picker.picked(parent.modelData)
                }
            }
        }
    }
    Rectangle {
        id: shades
        Layout.fillWidth: true
        Layout.preferredHeight: 130
        radius: 6
        color: Qt.hsva(picker.hue, 1, 1, 1)
        Rectangle {
            anchors.fill: parent
            radius: 6
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0; color: "#ffffffff" }
                GradientStop { position: 1; color: "#00ffffff" }
            }
        }
        Rectangle {
            anchors.fill: parent
            radius: 6
            gradient: Gradient {
                GradientStop { position: 0; color: "#00000000" }
                GradientStop { position: 1; color: "#ff000000" }
            }
        }
        Rectangle {
            x: picker.tint * shades.width - 7
            y: (1 - picker.light) * shades.height - 7
            width: 14
            height: 14
            radius: 7
            color: picker.value
            border.width: 2
            border.color: picker.light > 0.6 && picker.tint < 0.5 ? "#101014" : "#ffffff"
        }
        MouseArea {
            anchors.fill: parent
            preventStealing: true
            function pick(at) {
                picker.tint = Math.max(0, Math.min(1, at.x / width));
                picker.light = Math.max(0, Math.min(1, 1 - at.y / height));
                picker.send();
            }
            onPressed: mouse => pick(mouse)
            onPositionChanged: mouse => pick(mouse)
        }
    }
    Rectangle {
        id: hues
        Layout.fillWidth: true
        Layout.preferredHeight: 14
        radius: 7
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: "#ff0000" }
            GradientStop { position: 1 / 6; color: "#ffff00" }
            GradientStop { position: 2 / 6; color: "#00ff00" }
            GradientStop { position: 3 / 6; color: "#00ffff" }
            GradientStop { position: 4 / 6; color: "#0000ff" }
            GradientStop { position: 5 / 6; color: "#ff00ff" }
            GradientStop { position: 1; color: "#ff0000" }
        }
        Rectangle {
            x: picker.hue * (hues.width - width)
            anchors.verticalCenter: parent.verticalCenter
            width: 16
            height: 18
            radius: 6
            color: Qt.hsva(picker.hue, 1, 1, 1)
            border.width: 2
            border.color: "#ffffff"
        }
        MouseArea {
            anchors.fill: parent
            anchors.margins: -4
            preventStealing: true
            function pick(at) {
                picker.hue = Math.max(0, Math.min(0.999, (at.x - 4) / hues.width));
                if (picker.tint === 0)
                    picker.tint = 1; // on a grey, a hue alone would change nothing
                if (picker.light === 0)
                    picker.light = 1;
                picker.send();
            }
            onPressed: mouse => pick(mouse)
            onPositionChanged: mouse => pick(mouse)
        }
    }
    CField {
        id: code
        Layout.fillWidth: true
        implicitHeight: 34
        font.family: Theme.mono
        text: String(picker.value).toUpperCase()
        maximumLength: 7
        Accessible.name: "Code de la couleur"
        onEditingFinished: {
            const typed = text.trim().replace(/^#?/, "#").toLowerCase();
            if (/^#[0-9a-f]{6}$/.test(typed))
                picker.picked(typed);
            text = Qt.binding(() => String(picker.value).toUpperCase());
        }
    }
}
