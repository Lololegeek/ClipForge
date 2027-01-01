import QtQuick
import QtQuick.Layouts
import "../../../components"
import "../../../next/controls"
import "../../../next/editor"
import "../shapes.js" as Shapes

// The shapes of the crosshair, the front one first.
Section {
    id: list
    required property var draft
    readonly property int count: draft.design.layers.length
    readonly property bool full: count >= Shapes.MAX_LAYERS
    title: "Formes"
    detail: count + " / " + Shapes.MAX_LAYERS
    ColumnLayout {
        Layout.fillWidth: true
        spacing: 2
        Repeater {
            model: list.count
            LayerRow {
                required property int index
                readonly property int at: list.count - 1 - index
                Layout.fillWidth: true
                form: list.draft.design.layers[at] || Shapes.DEFAULTS
                current: list.draft.selected === at
                first: index === 0
                last: at === 0
                alone: list.count === 1
                full: list.full
                onClicked: list.draft.selected = at
                onMoved: step => list.draft.move(at, step)
                onDuplicated: list.draft.duplicate(at)
                onRemoved: list.draft.remove(at)
            }
        }
    }
    PushButton {
        id: add
        Layout.fillWidth: true
        iconName: "plus"
        text: "Ajouter une forme"
        enabled: !list.full
        onClicked: menu.popup(add, 0, add.height + 4)
    }
    CMenu {
        id: menu
        Repeater {
            model: Shapes.SHAPES
            CMenuItem {
                required property var modelData
                text: modelData.id === "image" ? "Image…" : modelData.name
                onTriggered: {
                    if (modelData.id !== "image")
                        return list.draft.add(modelData.id);
                    const picture = crosshairs.chooseImage();
                    if (picture.image)
                        list.draft.add("image", picture);
                }
            }
        }
    }
}
