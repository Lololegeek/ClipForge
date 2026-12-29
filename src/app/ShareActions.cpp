// Exports of the open montage: to a file the user names (classic editor), or in one click from the "Partager"
// panel of the new interface (file, clipboard or Discord).
#include "Controller.h"
#include "archive/ClipArchive.h"
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFontMetrics>
#include <QImage>
#include <QPainter>
#include <algorithm>
#include <utility>
namespace cf {
namespace {
// "Clipped with ClipForge" badge, drawn once for a 1080p frame and scaled by ffmpeg. Empty when it cannot be saved.
QString watermarkFile() {
    const int h = 96, pad = 14, logo = h - 2 * pad;
    QFont small("Segoe UI", 1), big("Segoe UI", 1);
    small.setPixelSize(22);
    big.setPixelSize(36);
    big.setBold(true);
    const int textW = std::max(QFontMetrics(small).horizontalAdvance("Clipped with"),
                               QFontMetrics(big).horizontalAdvance("ClipForge"));
    QImage badge(pad * 3 + logo + textW, h, QImage::Format_ARGB32_Premultiplied);
    badge.fill(Qt::transparent);
    QPainter g(&badge);
    g.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform | QPainter::TextAntialiasing);
    g.setPen(Qt::NoPen);
    g.setBrush(QColor(12, 14, 20, 175));
    g.drawRoundedRect(badge.rect(), h / 2.0, h / 2.0);
    QImage mark(":/assets/branding/clipforge-logo-rond.png");
    if (!mark.isNull())
        g.drawImage(QRect(pad, pad, logo, logo), mark);
    g.setPen(QColor(255, 255, 255, 190));
    g.setFont(small);
    g.drawText(QRect(pad * 2 + logo, 12, textW, 28), Qt::AlignLeft | Qt::AlignVCenter, "Clipped with");
    g.setPen(Qt::white);
    g.setFont(big);
    g.drawText(QRect(pad * 2 + logo, 38, textW, 46), Qt::AlignLeft | Qt::AlignVCenter, "ClipForge");
    g.end();
    const QString path = QDir::tempPath() + "/clipforge-watermark.png";
    return badge.save(path, "PNG") ? path : QString();
}
} // namespace
QString Controller::freeName(const QDir &dir, const QString &base, const QString &ext) {
    QString path = dir.filePath(base + "." + ext);
    for (int i = 2; QFileInfo::exists(path); ++i)
        path = dir.filePath(QString("%1 (%2).%3").arg(base).arg(i).arg(ext));
    return path;
}

void Controller::exportClip(QVariantMap o) {
    if (jobs_.busy()) {
        notify("Un export est déjà en cours.", true);
        return;
    }
    const QString ext = o.value("format", "mp4").toString();
    const QString label = ext == "gif" ? "GIF animé (*.gif)" : ext == "webp" ? "WebP animé (*.webp)" : "MP4 (*.mp4)";
    auto dest = QFileDialog::getSaveFileName(
        nullptr, "Exporter",
        settings_.clips + "/Export " + QDateTime::currentDateTime().toString("yyyy-MM-dd HH-mm-ss") + "." + ext,
        label);
    if (dest.isEmpty())
        return;
    if (!dest.endsWith("." + ext, Qt::CaseInsensitive))
        dest += "." + ext;
    startExport(o, dest);
}
void Controller::startExport(const QVariantMap &o, const QString &dest) {
    ExportOptions options;
    options.format = o.value("format", "mp4").toString();
    options.height = o.value("height", 0).toInt();
    options.fps = o.value("fps", 60).toInt();
    options.codec = o.value("codec", "h264").toString();
    options.crf = o.value("crf", 20).toInt();
    options.maxMB = o.value("maxMB", 0).toDouble();
    options.vertical = o.value("vertical", false).toBool();
    options.normalize = o.value("normalize", false).toBool();
    exportGame_ = library_.gameOf(project_.source); // the export belongs to the clip's game, not the running one
    if (o.value("watermark", false).toBool()) {
        options.watermark = watermarkFile();
        options.watermarkCorner = std::clamp(o.value("watermarkCorner", 3).toInt(), 0, 3);
    }
    auto project = project_;
    project.volume = o.value("volume", 1.0).toDouble();
    project.gameVolume = o.value("gameVolume", 1.0).toDouble();
    project.micVolume = o.value("micVolume", 1.0).toDouble();
    project.voiceVolume = o.value("voiceVolume", 1.0).toDouble();
    progress_ = 0;
    lastExport_.clear();
    if (!jobs_.exportVideo(project, dest, options) && sharing_)
        finishShare({});
}
QString Controller::exportsFolder() const {
    // A subfolder: the library watches only the clips folder itself, so exports do not come back as clips.
    const QString dir = settings_.clips + "/Exports";
    return QDir().mkpath(dir) ? dir : settings_.clips;
}
void Controller::shareClip(QVariantMap o, QString then) {
    if (jobs_.busy() || sharing_) {
        notify("Un export est déjà en cours.", true);
        return;
    }
    if (project_.source.isEmpty())
        return;
    const QString label = o.value("label").toString();
    const QString base = QFileInfo(project_.source).completeBaseName() + (label.isEmpty() ? "" : " " + label);
    sharing_ = true;
    shareThen_ = then;
    startExport(o, freeName(QDir(exportsFolder()), base, o.value("format", "mp4").toString()));
}
void Controller::finishShare(const QString &path) {
    if (!sharing_)
        return;
    sharing_ = false;
    const QString then = std::exchange(shareThen_, QString());
    if (!path.isEmpty() && then == "copy")
        copyFile(path);
    else if (!path.isEmpty() && then == "discord")
        uploadToDiscord(path, path, false, false);
    else if (!path.isEmpty() && then == "phone")
        offerToPhone(path, QFileInfo(path).completeBaseName());
    emit shareFinished(path, then);
}
void Controller::copyShareable(QString path) {
    if (!archive::isArchivePath(path)) {
        copyFile(path);
        return;
    }
    const QFileInfo clip(path);
    if (!clip.exists()) {
        notify("Fichier introuvable.", true);
        return;
    }
    if (copyWhenExported_.contains(path))
        return;
    const QDir dir(exportsFolder());
    const QFileInfo ready(dir.filePath(clip.completeBaseName() + ".mp4"));
    if (ready.size() > 0 && ready.lastModified() >= clip.lastModified()) {
        copyFile(ready.absoluteFilePath());
        return;
    }
    copyWhenExported_.insert(path);
    packer_.exportMp4(path, freeName(dir, clip.completeBaseName(), "mp4"));
    notify("Préparation du MP4 à coller…");
}
} // namespace cf
