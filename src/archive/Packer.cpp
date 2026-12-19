#include "archive/Packer.h"
#include "archive/ClipArchive.h"
#include "archive/Packing.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QUuid>
#include <cmath>
namespace cf::archive {
namespace {
QJsonObject probe(const QString &ffprobe, const QString &path, const std::atomic_bool *cancel) {
    QStringList in = inputArguments(path);
    in.removeAll("-i"); // ffprobe takes the file without -i
    QByteArray json;
    if (in.isEmpty() ||
        !runTool(ffprobe, QStringList{"-v", "error", "-show_format", "-show_streams", "-of", "json"} + in,
                 &json, nullptr, cancel))
        return {};
    return QJsonDocument::fromJson(json).object();
}
QJsonObject firstStream(const QJsonObject &probe, const QString &type) {
    for (const auto s : probe["streams"].toArray())
        if (s.toObject()["codec_type"] == type)
            return s.toObject();
    return {};
}
double duration(const QJsonObject &probe) {
    return probe["format"].toObject()["duration"].toString().toDouble();
}
} // namespace

bool runTool(const QString &program, const QStringList &args, QByteArray *out, QString *error,
             const std::atomic_bool *cancel, bool lowPriority) {
    QProcess p;
#ifdef Q_OS_WIN
    // IDLE_PRIORITY_CLASS: a background AV1 encode must never take processor time from a game.
    if (lowPriority)
        p.setCreateProcessArgumentsModifier(
            [](QProcess::CreateProcessArguments *a) { a->flags |= 0x00000040; });
#else
    Q_UNUSED(lowPriority)
#endif
    p.start(program, args);
    if (!p.waitForStarted(15000)) {
        if (error)
            *error = QFileInfo(program).fileName() + " ne démarre pas.";
        return false;
    }
    QByteArray stdOut, stdErr; // both drained while waiting, so a chatty tool never blocks on a full pipe
    while (!p.waitForFinished(200)) {
        stdOut += p.readAllStandardOutput();
        stdErr += p.readAllStandardError();
        if (cancel && cancel->load()) {
            p.kill();
            p.waitForFinished(5000);
            if (error)
                *error = "Annulé.";
            return false;
        }
        if (p.state() == QProcess::NotRunning)
            break;
    }
    stdOut += p.readAllStandardOutput();
    stdErr += p.readAllStandardError();
    if (out)
        *out = stdOut;
    if (p.exitStatus() != QProcess::NormalExit || p.exitCode() != 0) {
        if (error)
            *error = QString::fromUtf8(stdErr).trimmed().right(600);
        return false;
    }
    return true;
}

QString findAv1Encoder(const QString &ffmpeg, const QString &sample) {
    QByteArray list;
    if (!runTool(ffmpeg, {"-hide_banner", "-encoders"}, &list))
        return {};
    // FFmpeg lists hardware encoders that this PC may not have (av1_nvenc on a Radeon): each one is tried.
    for (const auto &name : usableCandidates("av1", availableEncoders(QString::fromUtf8(list))))
        if (runTool(ffmpeg, encoderTestArguments(name, sample)))
            return name;
    return {};
}

PackResult packClip(const PackRequest &r, const std::atomic_bool *cancel) {
    PackResult result;
    const QFileInfo source(r.source);
    if (!source.isFile()) {
        result.error = "Clip introuvable : " + source.fileName();
        return result;
    }
    if (QFileInfo::exists(r.destination)) {
        result.error = "Un fichier .cfclip existe déjà pour ce clip.";
        return result;
    }
    const QJsonObject before = probe(r.ffprobe, r.source, cancel);
    const QJsonObject video = firstStream(before, "video");
    if (video.isEmpty()) {
        result.error = "Vidéo illisible : " + source.fileName();
        return result;
    }
    const bool av1 = r.highCompression && !r.av1Encoder.isEmpty();
    if (r.highCompression && !av1)
        result.note = "Compression haute indisponible avec ce FFmpeg : clip rangé sans réencodage.";
    QDir().mkpath(r.tempDir);
    const QString temp =
        QDir(r.tempDir).filePath(".clipforge-" + QUuid::createUuid().toString(QUuid::Id128) + ".mkv");
    QStringList args;
    if (av1) {
        PackOptions o;
        o.codec = "av1";
        o.threads = r.threads;
        const auto rate = video["avg_frame_rate"].toString().split('/');
        if (rate.size() == 2 && rate[1].toDouble() > 0)
            o.frameRate = rate[0].toDouble() / rate[1].toDouble();
        args = packArguments(inputArguments(r.source), temp, o, r.av1Encoder, r.opus);
        result.encoder = r.av1Encoder;
    } else {
        // Stream copy: same pictures and sound, only the container changes. CBR filler NAL units (H.264
        // type 12, HEVC type 38) carry no picture and are dropped.
        args = {"-v",   "error", "-nostdin",      "-y", "-i", r.source, "-map", "0:v:0",
                "-map", "0:a?",  "-map_metadata", "0",  "-c", "copy"};
        const QString codec = video["codec_name"].toString();
        if (codec == "h264")
            args << "-bsf:v" << "filter_units=remove_types=12";
        else if (codec == "hevc")
            args << "-bsf:v" << "filter_units=remove_types=38";
        args << "-f" << "matroska" << temp;
        result.encoder = "copy";
    }
    QString error;
    if (!runTool(r.ffmpeg, args, nullptr, &error, cancel, av1)) {
        QFile::remove(temp);
        result.error = "Compression du clip impossible : " + error;
        return result;
    }
    QJsonObject meta{{"app", "ClipForge"},
                     {"source", sourceMetadata(r.source, before)},
                     {"encoding", QJsonObject{{"encoder", result.encoder},
                                              {"quality", av1 ? defaultQuality(r.av1Encoder) : -1},
                                              {"audio", av1 && r.opus ? "opus" : "copy"}}},
                     {"created", source.lastModified().toUTC().toString(Qt::ISODate)}};
    if (!r.game.isEmpty())
        meta["game"] = r.game;
    const bool written = write(temp, meta, r.destination, &error);
    QFile::remove(temp);
    if (!written) {
        result.error = error;
        return result;
    }
    // The original stays the reference: a .cfclip whose video does not match its checksum once read back,
    // that FFprobe cannot open or that lost time is discarded.
    const QJsonObject after = probe(r.ffprobe, r.destination, cancel);
    if (!verify(r.destination) || firstStream(after, "video").isEmpty() ||
        std::abs(duration(after) - duration(before)) > 0.25) {
        QFile::remove(r.destination);
        result.error = "Vérification du clip compressé ratée : l'original est conservé.";
        return result;
    }
    result.ok = true;
    result.archive = r.destination;
    result.before = source.size();
    result.after = QFileInfo(r.destination).size();
    return result;
}

bool exportMp4(const QString &ffmpeg, const QString &source, const QString &destination, QString *error,
               const std::atomic_bool *cancel) {
    if (QFileInfo::exists(destination)) {
        if (error)
            *error = "Choisissez un nouveau fichier de sortie.";
        return false;
    }
    const QStringList input = inputArguments(source, error);
    if (input.isEmpty())
        return false;
    const QString temp = QFileInfo(destination)
                             .absoluteDir()
                             .filePath(".clipforge-" + QUuid::createUuid().toString(QUuid::Id128) + ".mp4");
    if (!runTool(ffmpeg, mp4Arguments(input, temp), nullptr, error, cancel) || QFileInfo(temp).size() == 0 ||
        !QFile::rename(temp, destination)) {
        QFile::remove(temp);
        return false;
    }
    return true;
}
} // namespace cf::archive
