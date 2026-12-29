#include "MediaJobs.h"
#include "CaptionTrack.h"
#include "ClipInput.h"
#include "ExportArguments.h"
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QTimer>
#include <QUuid>
namespace cf {
MediaJobs::MediaJobs(QString t, QString c, QObject *p)
    : QObject(p), tools_(std::move(t)), cache_(std::move(c)) {
    QDir().mkpath(cache_);
}
MediaJobs::~MediaJobs() {
    for (auto p : findChildren<QProcess *>()) {
        if (p->state() != QProcess::NotRunning) {
            p->kill();
            p->waitForFinished(3000);
        }
    }
    if (!exportTemp_.isEmpty())
        QFile::remove(exportTemp_);
    if (!exportTexts_.isEmpty())
        QDir(exportTexts_).removeRecursively();
}
QString MediaJobs::tool(QString n) const {
    auto p = tools_ + "/" + n + ".exe";
    return QFileInfo::exists(p) ? p : QStandardPaths::findExecutable(n);
}
void MediaJobs::import(QString p, QString game, bool priority) {
    p = QFileInfo(p).absoluteFilePath();
    if (pending_.contains(p))
        return;
    if (queue_.size() >= 256) {
        emit failure("File d'importation pleine. Importez les fichiers par petits groupes.");
        return;
    }
    pending_.insert(p);
    // A clip the user just saved jumps ahead of a library scan so its thumbnail shows up immediately.
    if (priority)
        queue_.prepend({p, game});
    else
        queue_.enqueue({p, game});
    next();
}
void MediaJobs::next() {
    // Probing and thumbnailing are light, single-threaded processes: a few in parallel keep the library
    // filling quickly without competing with a game for the CPU.
    while (active_ < kParallelJobs && !queue_.isEmpty())
        run(queue_.dequeue());
}
void MediaJobs::run(Import job) {
    auto p = new QProcess(this);
    ++active_;
    p->setProgram(tool("ffprobe"));
    p->setArguments(
        withInput({"-v", "error", "-show_format", "-show_streams", "-of", "json", job.path}, job.path, true));
    auto timeout = new QTimer(p);
    timeout->setSingleShot(true);
    timeout->setInterval(20000);
    connect(timeout, &QTimer::timeout, p, &QProcess::kill);
    timeout->start();
    connect(p, &QProcess::errorOccurred, this, [this, p, job](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            emit failure("FFprobe introuvable. Vérifiez la distribution.");
            pending_.remove(job.path);
            --active_;
            p->deleteLater();
            next();
        }
    });
    connect(p, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
            [this, p, job](int code, QProcess::ExitStatus status) {
                auto root = QJsonDocument::fromJson(p->readAllStandardOutput()).object();
                auto format = root["format"].toObject();
                bool video = false;
                for (auto stream : root["streams"].toArray())
                    if (stream.toObject()["codec_type"] == "video")
                        video = true;
                if (code || status != QProcess::NormalExit || !video) {
                    emit failure("Vidéo invalide ou inaccessible : " + QFileInfo(job.path).fileName());
                    pending_.remove(job.path);
                    --active_;
                    p->deleteLater();
                    next();
                    return;
                }
                QFileInfo f(job.path);
                double duration = format["duration"].toString().toDouble();
                emit imported({{"path", job.path},
                               {"name", f.completeBaseName()},
                               {"size", f.size()},
                               {"duration", duration},
                               {"created", f.lastModified().toString(Qt::ISODateWithMs)},
                               {"game", job.game}});
                auto hash = QCryptographicHash::hash((job.path + QString::number(f.size()) +
                                                      QString::number(f.lastModified().toMSecsSinceEpoch()))
                                                         .toUtf8(),
                                                     QCryptographicHash::Sha256)
                                .toHex();
                QString image = cache_ + "/" + hash + ".jpg";
                p->deleteLater();
                if (QFileInfo(image).size() > 0) {
                    // Same path, size and modification time: the cached thumbnail is still valid.
                    emit thumbnail(job.path, image);
                    pending_.remove(job.path);
                    --active_;
                    next();
                    return;
                }
                auto thumb = new QProcess(this);
                connect(thumb, &QProcess::errorOccurred, this, [this, thumb, job](QProcess::ProcessError e) {
                    if (e == QProcess::FailedToStart) {
                        pending_.remove(job.path);
                        --active_;
                        thumb->deleteLater();
                        next();
                    }
                });
                connect(thumb, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
                        [this, thumb, job, image](int c, QProcess::ExitStatus) {
                            if (c == 0 && QFileInfo::exists(image))
                                emit thumbnail(job.path, image);
                            pending_.remove(job.path);
                            --active_;
                            thumb->deleteLater();
                            next();
                        });
                QTimer::singleShot(20000, thumb, [thumb] {
                    if (thumb->state() != QProcess::NotRunning)
                        thumb->kill();
                });
                thumb->start(tool("ffmpeg"), withInput({"-v", "error", "-nostdin", "-y", "-ss",
                                                        QString::number(std::min(1.0, duration / 2)), "-i",
                                                        job.path, "-frames:v", "1", "-an", "-sn", "-vf",
                                                        "scale=480:-2:flags=fast_bilinear", "-q:v", "4",
                                                        "-threads", "1", image},
                                                       job.path));
            });
    p->start();
}
bool MediaJobs::exportVideo(EditProject project, QString dest, ExportOptions o) {
    auto e = project.validate();
    if (!e.isEmpty()) {
        emit failure(e);
        return false;
    }
    if (exporter_) {
        emit failure("Un export est déjà en cours.");
        return false;
    }
    if (QFileInfo(dest).absoluteFilePath() == QFileInfo(project.source).absoluteFilePath() ||
        QFileInfo::exists(dest)) {
        emit failure("Choisissez un nouveau fichier de sortie pour préserver les vidéos existantes.");
        return false;
    }
    if (!QStringList{"h264", "hevc", "copy"}.contains(o.codec) || !QStringList{"mp4", "gif", "webp"}.contains(o.format) ||
        o.fps < 1 || o.fps > 144 || o.height < 0 || o.height > 4320 || o.maxMB < 0 || o.crf < 0 || o.crf > 51) {
        emit failure("Paramètres d'export invalides.");
        return false;
    }
    if (o.codec == "copy") {
        const auto why = o.format != "mp4" || o.normalize || !o.watermark.isEmpty()
                             ? QString("L'export sans perte garde la vidéo telle quelle : retire les effets.")
                             : project.losslessObstacle();
        if (!why.isEmpty()) {
            emit failure(why);
            return false;
        }
    }
    if (!project.captions.isEmpty() && o.codec != "copy") {
        exportTexts_ = QDir::tempPath() + "/clipforge-texts-" + QUuid::createUuid().toString(QUuid::Id128);
        o.captions = writeCaptionTrack(project, exportSize(project, o), exportTexts_);
        if (o.captions.isEmpty() && !captionSpans(project).isEmpty()) {
            QDir(exportTexts_).removeRecursively();
            exportTexts_.clear();
            emit failure("Impossible de préparer les textes dans le dossier temporaire.");
            return false;
        }
    }
    exportTemp_ = QFileInfo(dest).absolutePath() + "/.clipforge-" + QUuid::createUuid().toString(QUuid::Id128) +
                  "." + o.format;
    auto p = new QProcess(this);
    exporter_ = p;
    emit exportBusy(true);
    const double total = project.length();
    connect(p, &QProcess::readyReadStandardOutput, this, [this, p, total] {
        for (auto line : p->readAllStandardOutput().split('\n'))
            if (line.startsWith("out_time_us="))
                emit exportProgress(std::clamp(line.mid(12).toDouble() / 1000000.0 / total, 0.0, 1.0));
    });
    connect(p, &QProcess::errorOccurred, this, [this, p](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            emit failure("FFmpeg introuvable.");
            QFile::remove(exportTemp_);
            endExport();
            p->deleteLater();
        }
    });
    connect(p, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
            [this, p, dest](int code, QProcess::ExitStatus status) {
                bool ok = !exportCancelled_ && code == 0 && status == QProcess::NormalExit &&
                          QFileInfo(exportTemp_).size() > 0 && QFile::rename(exportTemp_, dest);
                if (exportCancelled_) {
                    QFile::remove(exportTemp_);
                } else if (ok) {
                    emit exportProgress(1);
                    emit exported(dest);
                } else {
                    emit failure("Export impossible : " +
                                 QString::fromUtf8(p->readAllStandardError()).right(1600));
                    QFile::remove(exportTemp_);
                }
                endExport();
                p->deleteLater();
            });
    exportCancelled_ = false;
    p->start(tool("ffmpeg"), exportArguments(project, exportTemp_, o));
    return true;
}
void MediaJobs::endExport() {
    if (!exportTexts_.isEmpty())
        QDir(exportTexts_).removeRecursively();
    exportTexts_.clear();
    exportTemp_.clear();
    exportCancelled_ = false;
    exporter_ = nullptr;
    emit exportBusy(false);
}
void MediaJobs::cancelExport() {
    if (!exporter_)
        return;
    exportCancelled_ = true;
    exporter_->kill();
}
void MediaJobs::trimTail(QString path, double seconds) {
    const QFileInfo f(path);
    const QString temp = f.absolutePath() + "/.clipforge-" + QUuid::createUuid().toString(QUuid::Id128) + ".mp4";
    auto p = new QProcess(this);
    auto done = [this, p, path, temp](bool ok) {
        // The full replay stays untouched whenever the shortened copy cannot replace it. It is set aside
        // rather than deleted first: if the copy cannot take its name (file locked by an antivirus or the
        // indexer), the original comes back instead of both being lost.
        const QString backup = temp + ".orig";
        bool replaced = false;
        if (ok && QFileInfo(temp).size() > 0 && QFile::rename(path, backup)) {
            replaced = QFile::rename(temp, path);
            if (replaced)
                QFile::remove(backup);
            else
                QFile::rename(backup, path);
        }
        if (!replaced) {
            QFile::remove(temp);
            emit failure("Raccourcissement impossible : le clip complet est conservé.");
        }
        emit trimmed(path);
        p->deleteLater();
    };
    connect(p, &QProcess::errorOccurred, this, [done](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart)
            done(false);
    });
    connect(p, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
            [done](int code, QProcess::ExitStatus status) { done(code == 0 && status == QProcess::NormalExit); });
    // make_zero: the clip openly starts on the keyframe before the cut (2 s earlier at most). Otherwise the MP4 hides
    // these pictures, a .cfclip cannot, and the packed clip is refused because its length differs.
    p->start(tool("ffmpeg"), {"-v", "error", "-nostdin", "-y", "-sseof", QString::number(-seconds, 'f', 3), "-i",
                              path, "-map", "0", "-c", "copy", "-avoid_negative_ts", "make_zero", "-movflags", "+faststart", temp});
}
void MediaJobs::shrink(QString source, double seconds, double maxMB, QString dest) {
    // Same budget as the "Discord" export preset: 4 % container margin, 96 kbit/s audio, lower resolution when tight.
    const int kbps = std::max(150, int(maxMB * 8192 * 0.96 / std::max(0.5, seconds)) - 96);
    const int height = kbps < 1500 ? 480 : kbps < 3500 ? 720 : 1080;
    auto p = new QProcess(this);
    auto done = [this, p, source, dest](bool ok) {
        ok = ok && QFileInfo(dest).size() > 0;
        if (!ok)
            QFile::remove(dest);
        emit shrunk(source, dest, ok);
        p->deleteLater();
    };
    connect(p, &QProcess::errorOccurred, this, [done](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart)
            done(false);
    });
    connect(p, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
            [done](int code, QProcess::ExitStatus status) { done(code == 0 && status == QProcess::NormalExit); });
    p->start(tool("ffmpeg"),
             withInput({"-v", "error", "-nostdin", "-y", "-i", source, "-map", "0:v:0", "-map", "0:a:0?", "-vf",
                        QString("fps=30,scale=-2:'min(ih,%1)':flags=lanczos").arg(height), "-c:v", "libx264",
                        "-preset", "fast", "-b:v", QString("%1k").arg(kbps), "-maxrate",
                        QString("%1k").arg(kbps * 3 / 2), "-bufsize", QString("%1k").arg(kbps * 2), "-pix_fmt",
                        "yuv420p", "-c:a", "aac", "-b:a", "96k", "-threads", "4", "-movflags", "+faststart", dest},
                       source));
}
void MediaJobs::snapshot(QString source, double seconds, QString dest) {
    QDir().mkpath(QFileInfo(dest).absolutePath());
    auto p = new QProcess(this);
    connect(p, &QProcess::errorOccurred, this, [this, p](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            emit failure("FFmpeg introuvable.");
            p->deleteLater();
        }
    });
    connect(p, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
            [this, p, dest](int code, QProcess::ExitStatus) {
                if (code == 0 && QFileInfo(dest).size() > 0)
                    emit snapshotReady(dest);
                else
                    emit failure("Capture d'image impossible : " +
                                 QString::fromUtf8(p->readAllStandardError()).right(400));
                p->deleteLater();
            });
    // Seeking after -i decodes up to the exact frame, which matters after frame-by-frame stepping.
    p->start(tool("ffmpeg"), withInput({"-v", "error", "-nostdin", "-y", "-i", source, "-ss",
                                        QString::number(seconds, 'f', 3), "-frames:v", "1", dest},
                                       source));
}

} // namespace cf
