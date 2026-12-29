import QtQuick

// Turns what the application announces into toasts.
QtObject {
    id: feed
    required property var toasts
    required property var library
    property string label: ""   // what is being shared, set by the share panel
    property bool assembling: false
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
        function onBestOfChanged() {
            if (appController.bestOfBusy === feed.assembling)
                return;
            feed.assembling = appController.bestOfBusy;
            if (feed.assembling)
                feed.toasts.show({
                    key: "bestof",
                    title: "Best-of en préparation",
                    life: 0,
                    progress: () => appController.bestOfProgress,
                    actions: [{ name: "Annuler", run: () => appController.cancelBestOf() }]
                });
        }
        function onBestOfFinished(path, error) {
            feed.toasts.close("bestof");
            if (path)
                feed.toasts.show({
                    key: "bestof",
                    title: "Best-of prêt",
                    sub: path.split(/[\\/]/).pop(),
                    life: 15000,
                    actions: [{ name: "Copier", run: () => appController.copyFile(path) }, { name: "Téléphone", run: () => appController.sendToPhone(path) }]
                });
            else if (error)
                feed.toasts.show({ title: "Best-of impossible", sub: error, error: true });
        }
        function onShareFinished(path, then) {
            feed.toasts.close("share");
            if (!path)
                return;
            if (then === "") // the clipboard, Discord and the phone have their own message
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
