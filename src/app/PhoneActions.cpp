// "Vers le téléphone": the video is offered on the local network behind a QR code.
#include "Controller.h"
#include "archive/ClipArchive.h"
#include <QDir>
#include <QFileInfo>
namespace cf {
void Controller::offerToPhone(const QString &file, const QString &name) {
    if (phone_.start(file, name))
        emit phoneReady();
    else
        notify(phone_.error(), true);
}
void Controller::sendToPhone(QString path) {
    const QFileInfo clip(path);
    if (!clip.exists()) {
        notify("Fichier introuvable.", true);
        return;
    }
    if (!archive::isArchivePath(path)) {
        offerToPhone(path, clip.completeBaseName());
        return;
    }
    // Phones cannot read a .cfclip: they get its MP4 copy.
    const QDir dir(exportsFolder());
    const QFileInfo ready(dir.filePath(clip.completeBaseName() + ".mp4"));
    if (ready.size() > 0 && ready.lastModified() >= clip.lastModified()) {
        offerToPhone(ready.absoluteFilePath(), clip.completeBaseName());
        return;
    }
    if (phoneWhenExported_.contains(path))
        return;
    phoneWhenExported_.insert(path);
    packer_.exportMp4(path, freeName(dir, clip.completeBaseName(), "mp4"));
    notify("Préparation de la vidéo pour ton téléphone…");
}
} // namespace cf
