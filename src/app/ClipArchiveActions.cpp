// .cfclip in the app: new replays are stored as ClipForge clips, played through a cached .mkv, exported to
// MP4, and opened or exported from Windows Explorer.
#include "Controller.h"
#include "archive/ClipArchive.h"
#include "library/ClipPath.h"
#include <QLocale>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTimer>
#include <algorithm>
namespace cf {
namespace {
// Playback cache: big enough for a few clips, trimmed from the oldest file not used in the last hour.
constexpr qint64 kPlaybackCacheBytes = 1500LL * 1024 * 1024;
} // namespace

void Controller::connectPacker() {
    connect(&packer_, &ClipPacker::packed, this, &Controller::clipPacked);
    connect(&packer_, &ClipPacker::packFailed, this, [this](QString source, QString message) {
        notify(message + " (" + QFileInfo(source).fileName() + ")", true);
    });
    connect(&packer_, &ClipPacker::exported, this, [this](QString clip, QString mp4) {
        lastExport_ = mp4;
        if (copyWhenExported_.remove(clip)) {
            copyFile(mp4);
            emit changed();
            return;
        }
        if (phoneWhenExported_.remove(clip)) {
            offerToPhone(mp4, QFileInfo(mp4).completeBaseName());
            emit changed();
            return;
        }
        jobs_.import(mp4, library_.gameOf(clip));
        notify("Export MP4 terminé : " + QFileInfo(mp4).fileName() + " (cliquez pour l'ouvrir)");
        notifyClip_ = mp4;
        emit changed();
    });
    connect(&packer_, &ClipPacker::exportFailed, this,
            [this](QString clip, QString message) {
                copyWhenExported_.remove(clip);
                phoneWhenExported_.remove(clip);
                notify(message, true);
            });
}

void Controller::packWhenReady(const QString &path, const QString &game, int attempt) {
    // An automatic Discord send still reads the MP4: compress it once the send is over (at most ~10 min).
    if (discordDurations_.contains(path) && attempt < 120) {
        QTimer::singleShot(5000, this,
                           [this, path, game, attempt] { packWhenReady(path, game, attempt + 1); });
        return;
    }
    if (QFileInfo::exists(path))
        packer_.pack(path, game, stored().highCompression);
}

void Controller::clipPacked(const QString &source, const QString &archive, qint64 before, qint64 after,
                            const QString &note) {
    // The library row keeps its id, favourite, tags, markers and thumbnail; only the file changes.
    if (!library_.moveFile(source, archive, after))
        jobs_.import(archive, library_.gameOf(source));
    if (lastClip_ == source)
        lastClip_ = archive;
    if (notifyClip_ == source)
        notifyClip_ = archive;
    if (sameClipPath(selected_.value("path").toString(), source)) {
        // The editor has this clip open: switch it to the new file so the MP4 can be deleted.
        selected_["path"] = archive;
        if (sameClipPath(project_.source, source))
            project_.source = archive;
        emit selectionChanged();
    }
    removeOriginal(source, 0);
    static bool noteShown = false;
    if (!note.isEmpty() && !noteShown) {
        noteShown = true;
        notify(note, true);
    } else if (after < before) {
        // One decimal: an AV1 clip is often under 1 Mo, which rounded to "0 Mo".
        const QLocale fr(QLocale::French);
        notify(QString("Clip compressé : %1 Mo → %2 Mo")
                   .arg(fr.toString(before / 1048576.0, 'f', 1), fr.toString(after / 1048576.0, 'f', 1)), false, false);
    }
    emit changed();
}

void Controller::removeOriginal(const QString &path, int attempt) {
    if (!QFileInfo::exists(path) || QFile::remove(path)) {
        pendingRemoval_.remove(path);
        return;
    }
    // Windows refuses while a player or an upload still has the file open: try again for about 10 minutes.
    pendingRemoval_.insert(path);
    if (attempt < 20)
        QTimer::singleShot(30000, this, [this, path, attempt] { removeOriginal(path, attempt + 1); });
    else
        notify("Clip compressé, mais l'original n'a pas pu être supprimé : " + QFileInfo(path).fileName(),
               true);
}

QString Controller::playable(QString path) {
    if (!archive::isArchivePath(path) || !QFileInfo(path).isFile())
        return path;
    const QFileInfo f(path);
    const QDir dir(data_ + "/playback");
    dir.mkpath(".");
    const QString key = QCryptographicHash::hash((f.absoluteFilePath() + QString::number(f.size()) +
                                                  QString::number(f.lastModified().toMSecsSinceEpoch()))
                                                     .toUtf8(),
                                                 QCryptographicHash::Sha1)
                            .toHex()
                            .left(20);
    const QString out = dir.filePath(key + ".mkv");
    if (QFileInfo(out).size() > 0)
        return out;
    auto files = dir.entryInfoList({"*.mkv"}, QDir::Files, QDir::Time | QDir::Reversed); // oldest first
    qint64 total = 0;
    for (const auto &c : files)
        total += c.size();
    const auto now = QDateTime::currentDateTime();
    for (const auto &c : files) {
        if (total + f.size() <= kPlaybackCacheBytes)
            break;
        if (c.lastModified().secsTo(now) > 3600 && QFile::remove(c.absoluteFilePath()))
            total -= c.size();
    }
    QString error;
    if (!archive::extractPayload(path, out, &error)) {
        notify(error, true);
        return path;
    }
    return out;
}

void Controller::handleLaunch(const LaunchRequest &request) {
    static const QStringList videos{"mp4", "mkv", "mov", "webm", "avi", "cfclip"};
    const QFileInfo f(request.path);
    switch (request.action) {
    case LaunchRequest::None:
        return;
    case LaunchRequest::Show:
        emit showWindow();
        return;
    case LaunchRequest::Open: {
        emit showWindow();
        if (!f.isFile()) {
            notify("Clip introuvable : " + f.fileName(), true);
            return;
        }
        if (!videos.contains(f.suffix().toLower())) {
            notify("ClipForge n'ouvre pas ce type de fichier : " + f.fileName(), true);
            return;
        }
        const auto row = library_.byPath(f.absoluteFilePath());
        if (!row.isEmpty()) {
            openClip(row);
            return;
        }
        // A clip from another folder (or a copy from a friend): it joins the library, then opens.
        pendingOpen_ = f.absoluteFilePath();
        jobs_.import(pendingOpen_);
        return;
    }
    case LaunchRequest::ExportMp4:
        if (!f.isFile()) {
            notify("Clip introuvable : " + f.fileName(), true);
            return;
        }
        if (!archive::isArchivePath(request.path)) {
            notify("Seuls les clips .cfclip s'exportent en MP4 : " + f.fileName(), true);
            return;
        }
        exportMp4(f.absoluteFilePath());
        return;
    }
}

void Controller::openWhenImported(const QVariantMap &data) {
    const QString path = QFileInfo(data.value("path").toString()).absoluteFilePath();
    if (pendingOpen_.isEmpty() || !sameClipPath(path, pendingOpen_))
        return;
    pendingOpen_.clear();
    const auto row = library_.byPath(path);
    openClip(row.isEmpty() ? data : row);
}

void Controller::exportMp4(QString path) {
    if (!QFileInfo::exists(path)) {
        notify("Fichier introuvable.", true);
        return;
    }
    const QFileInfo f(path);
    QString dest = f.absoluteDir().filePath(f.completeBaseName() + ".mp4");
    for (int i = 2; QFileInfo::exists(dest); ++i)
        dest = f.absoluteDir().filePath(QString("%1 (%2).mp4").arg(f.completeBaseName()).arg(i));
    packer_.exportMp4(path, dest);
    notify("Export MP4 lancé : " + QFileInfo(dest).fileName());
}
} // namespace cf
