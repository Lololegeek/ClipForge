import QtQuick
import QtQuick.Layouts
import "../../../components"
import "../../../next/controls"

// Way back, name, history and sharing.
RowLayout {
    id: bar
    required property var draft
    signal closed
    spacing: 8
    PushButton {
        iconName: "back"
        text: "Viseurs"
        onClicked: bar.closed()
    }
    CField {
        Layout.fillWidth: true
        Layout.maximumWidth: 280
        implicitHeight: 36
        maximumLength: 40
        text: bar.draft.design.name
        Accessible.name: "Nom du viseur"
        onTextEdited: if (text.trim())
            bar.draft.rename(text)
        onEditingFinished: text = Qt.binding(() => bar.draft.design.name)
    }
    Item {
        Layout.fillWidth: true
    }
    PushButton {
        quiet: true
        iconName: "undo"
        tip: "Annuler"
        enabled: bar.draft.canUndo
        onClicked: bar.draft.undo()
    }
    PushButton {
        quiet: true
        iconName: "redo"
        tip: "Rétablir"
        enabled: bar.draft.canRedo
        onClicked: bar.draft.redo()
    }
    PushButton {
        iconName: "copy"
        text: "Copier le code"
        onClicked: crosshairs.copyCode(bar.draft.design)
    }
}
