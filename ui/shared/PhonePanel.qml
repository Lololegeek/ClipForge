import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme"
import "../next/controls"

// QR code of the video offered on the local network. Closing it stops the sharing.
Popup {
    id: panel
    readonly property var share: appController.phone
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: 380
    padding: 24
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape
    Overlay.modal: Rectangle {
        color: "#a8060608"
    }
    onClosed: share.stop()
    Connections {
        target: appController
        function onPhoneReady() {
            panel.open();
        }
    }
    background: Rectangle {
        radius: 14
        color: Theme.navigation
        border.color: Theme.edge
    }
    contentItem: ColumnLayout {
        spacing: 14
        Text {
            Layout.fillWidth: true
            text: "Vers ton téléphone"
            color: Theme.text
            font.family: Theme.font
            font.pixelSize: 20
            font.weight: Font.DemiBold
        }
        Text {
            Layout.fillWidth: true
            text: panel.share.name
            color: Theme.secondary
            elide: Text.ElideMiddle
            font.family: Theme.font
            font.pixelSize: 14
        }
        Rectangle {
            visible: panel.share.active
            Layout.alignment: Qt.AlignHCenter
            implicitWidth: 260
            implicitHeight: 260
            radius: 10
            color: "#ffffff"
            Image {
                anchors.fill: parent
                anchors.margins: 6
                source: panel.share.code
                smooth: false
                fillMode: Image.PreserveAspectFit
                Accessible.name: "QR code à scanner"
            }
        }
        Text {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: {
                const s = panel.share;
                if (!s.active)
                    return s.error || "Le partage s'est arrêté après dix minutes sans activité.";
                if (s.progress >= 1)
                    return "Vidéo envoyée. Tu peux fermer.";
                if (s.progress > 0)
                    return "Envoi : " + Math.round(s.progress * 100) + " %";
                return s.opened ? "Page ouverte sur ton téléphone." : "Scanne ce code avec l'appareil photo, téléphone sur le même Wi-Fi que ce PC.";
            }
            color: Theme.text
            wrapMode: Text.Wrap
            font.family: Theme.font
            font.pixelSize: 14
        }
        TextEdit {
            visible: panel.share.active
            Layout.fillWidth: true
            text: panel.share.url
            readOnly: true
            selectByMouse: true
            wrapMode: TextEdit.WrapAnywhere
            horizontalAlignment: Text.AlignHCenter
            color: Theme.secondary
            selectionColor: Theme.accent
            font.family: Theme.font
            font.pixelSize: 13
        }
        Text {
            visible: panel.share.active && !panel.share.opened
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: "Rien ne passe par Internet. Si Windows demande l'autorisation, accepte pour les réseaux privés."
            color: Theme.secondary
            wrapMode: Text.Wrap
            font.family: Theme.font
            font.pixelSize: 13
        }
        PushButton {
            Layout.fillWidth: true
            text: "Fermer"
            onClicked: panel.close()
        }
    }
}
