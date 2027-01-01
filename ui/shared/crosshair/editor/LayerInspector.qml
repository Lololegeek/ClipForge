import QtQuick
import QtQuick.Layouts
import "../../../next/editor"
import "../controls"
import "../shapes.js" as Shapes

// Every value of the selected shape.
ColumnLayout {
    id: inspector
    required property var draft
    readonly property var form: draft.layer || Shapes.DEFAULTS
    readonly property var kind: Shapes.shapeOf(form.shape)
    spacing: 0
    Section {
        title: inspector.kind.name
        Repeater {
            model: inspector.kind.fields
            ValueSlider {
                required property var modelData
                label: modelData.label
                from: modelData.from
                to: modelData.to
                unit: modelData.unit || ""
                value: inspector.form[modelData.key]
                onMoved: v => inspector.draft.edit({ [modelData.key]: v })
            }
        }
        SidesPicker {
            visible: !!inspector.kind.sides
            label: inspector.kind.sides || ""
            form: inspector.form
            onChanged: values => inspector.draft.edit(values)
        }
    }
    Section {
        title: inspector.kind.id === "image" ? "Transparence" : "Couleur"
        ColorField {
            visible: inspector.kind.id !== "image"
            label: "Forme"
            value: inspector.form.color
            onPicked: color => inspector.draft.edit({ color: color })
        }
        ColorField {
            visible: inspector.kind.id !== "image" && inspector.form.outline > 0
            label: "Contour"
            value: inspector.form.outlineColor
            onPicked: color => inspector.draft.edit({ outlineColor: color })
        }
        ValueSlider {
            label: "Opacité"
            from: 5
            to: 100
            unit: " %"
            value: Math.round(inspector.form.opacity * 100)
            onMoved: v => inspector.draft.edit({ opacity: v / 100 })
        }
    }
    Section {
        title: "Place"
        last: true
        Repeater {
            model: Shapes.PLACE
            ValueSlider {
                required property var modelData
                label: modelData.label
                from: modelData.from
                to: modelData.to
                value: inspector.form[modelData.key]
                onMoved: v => inspector.draft.edit({ [modelData.key]: v })
            }
        }
    }
}
