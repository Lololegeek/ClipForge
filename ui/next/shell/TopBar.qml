import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../theme"
import "../controls"

Rectangle {
    id: bar
    property string view: "clips"
    signal go(string view)
    signal searchRequested
    signal replayRequested(Item from)
    implicitHeight: 52
    color: Theme.canvas
    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 3 * windowFrame.buttonWidth + 10
        spacing: 4
        AbstractButton {
            implicitWidth: brand.width + 16
            Layout.fillHeight: true
            Accessible.name: "ClipForge, tous les clips"
            onClicked: bar.go("home")
            HoverHandler {
                cursorShape: Qt.PointingHandCursor
            }
            contentItem: Item {
                Row {
                    id: brand
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 10
                    Image {
                        source: "qrc:/assets/icons/clipforge-mark.svg"
                        sourceSize.width: 26
                        sourceSize.height: 26
                    }
                    Text {
                        visible: window.width >= 1060
                        anchors.verticalCenter: parent.verticalCenter
                        text: "ClipForge"
                        color: Theme.text
                        font.family: Theme.font
                        font.pixelSize: 16
                        font.weight: Font.DemiBold
                    }
                }
            }
        }
        Repeater {
            model: [{ id: "clips", name: "Clips" }, { id: "games", name: "Jeux" }, { id: "stats", name: "Stats" }, { id: "crosshair", name: "Viseur" }, { id: "settings", name: "Paramètres" }]
            PushButton {
                required property var modelData
                readonly property bool current: bar.view === modelData.id || bar.view === "editor" && modelData.id === "clips"
                quiet: !current
                text: modelData.name
                tone: current || hovered ? Theme.text : Theme.secondary
                onClicked: bar.go(modelData.id)
            }
        }
        Item {
            Layout.fillWidth: true
            Layout.minimumWidth: 8
        }
        AbstractButton {
            id: find
            Layout.fillWidth: true
            Layout.preferredWidth: 420
            Layout.maximumWidth: 420
            Layout.minimumWidth: window.width >= 1060 ? 160 : 90 // the smallest window has room for the icon and a word
            implicitHeight: 36
            hoverEnabled: true
            Accessible.name: "Rechercher un clip, une action ou un réglage"
            onClicked: bar.searchRequested()
            HoverHandler {
                cursorShape: Qt.IBeamCursor
            }
            contentItem: RowLayout {
                spacing: 9
                Icon {
                    Layout.leftMargin: 11
                    name: "search"
                    size: 16
                    color: Theme.muted
                }
                Text {
                    Layout.fillWidth: true
                    text: "Clip, action ou réglage"
                    elide: Text.ElideRight
                    color: Theme.muted
                    font.family: Theme.font
                    font.pixelSize: 14
                }
                Kbd {
                    visible: window.width >= 1060
                    Layout.rightMargin: 8
                    text: "Ctrl K"
                }
            }
            background: Rectangle {
                radius: Theme.radiusSm
                color: find.hovered ? Theme.surface : Theme.navigation
                border.width: find.visualFocus ? 2 : 0
                border.color: Theme.accent
            }
        }
        Item {
            Layout.fillWidth: true
            Layout.minimumWidth: 8
        }
        PushButton {
            visible: appController.updateState === "available" || appController.updateState === "downloading" || appController.updateState === "ready"
            iconName: "down"
            text: window.width >= 1200 ? "Mise à jour" : ""
            tip: "ClipForge " + appController.updateVersion
            onClicked: window.showUpdate()
        }
        ReplayPill {
            onPanelRequested: from => bar.replayRequested(from)
        }
    }
}
