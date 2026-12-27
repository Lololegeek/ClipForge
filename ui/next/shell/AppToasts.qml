import QtQuick

// Turns what the application announces into toasts.
QtObject {
    id: feed
    required property var toasts
    required property var library
    property string label: ""   // what is being shared, set by the share panel
    signal opened(int clipId)
    property Connections source: Connections {
        target: appController
        function onNoticed(text, error) {
            feed.toasts.show({ title: text, error: error, key: text });
        }
        function onClipReady(id) {
            const clip = clipLibrary.byId(id);
            feed.toasts.show({
                key: "clip",
                title: "Clip gardé",
                sub: clip.name,
                image: () => {
                    feed.library.byId; // the thumbnail arrives a moment later
                    return clipLibrary.byId(id).thumbnail || "";
                },
                actions: [{ name: "Ouvrir", run: () => feed.opened(id) }]
            });
        }
        function onShareFinished(path, then) {
            feed.toasts.close("share");
            if (!path)
                return;
            if (then === "") // the clipboard and Discord have their own message
                feed.toasts.show({
                    title: "Export terminé",
                    sub: path.split(/[\\/]/).pop(),
                    life: 9000,
                    actions: [{ name: "Copier", run: () => appController.copyFile(path) }, { name: "Afficher", run: () => appController.reveal(path) }]
                });
        }
    }
    function sharing(name, target, image) {
        toasts.show({
            key: "share",
            title: "Export de « " + name + " »",
            sub: target,
            image: image,
            life: 0,
            progress: () => appController.exportProgress,
            actions: [{ name: "Annuler", run: () => appController.cancelExport() }]
        });
    }
}
