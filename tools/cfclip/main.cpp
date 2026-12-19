// cfclip: command-line prototype of ClipForge's own clip format (.cfclip).
//
//   cfclip pack <clip.mp4> [<out.cfclip>] [--codec av1|hevc] [--encoder NAME] [--quality N] [--preset N]
//               [--game NAME] [--ffmpeg DIR]
//   cfclip mp4 <clip.cfclip> [<out.mp4>] [--quality N | --copy] [--ffmpeg DIR]
//   cfclip info <clip.cfclip>
//   cfclip verify <clip.cfclip>
//   cfclip extract <clip.cfclip> <out.mkv>
//
// The original clip is never modified or deleted.
#include "archive/ClipArchive.h"
#include "archive/Packing.h"
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QProcess>
#include <QStandardPaths>
#include <QTextStream>
#include <QUuid>
#include <cstdio>
namespace {
QTextStream out(stdout), err(stderr);

int failWith(const QString &message) {
    err << "cfclip: " << message << Qt::endl;
    return 1;
}

QString tool(const QString &dir, const QString &name) {
    if (!dir.isEmpty()) {
        for (const auto &candidate : {name + ".exe", name}) {
            const QString p = QDir(dir).filePath(candidate);
            if (QFileInfo(p).isExecutable())
                return p;
        }
    }
    return QStandardPaths::findExecutable(name);
}

bool run(const QString &program, const QStringList &args, QByteArray *stdOut = nullptr,
         QString *error = nullptr) {
    QProcess p;
    p.setProcessChannelMode(QProcess::SeparateChannels);
    p.start(program, args);
    if (!p.waitForStarted()) {
        if (error)
            *error = program + " ne démarre pas.";
        return false;
    }
    p.waitForFinished(-1);
    if (stdOut)
        *stdOut = p.readAllStandardOutput();
    if (p.exitStatus() != QProcess::NormalExit || p.exitCode() != 0) {
        if (error)
            *error = QString::fromUtf8(p.readAllStandardError()).trimmed().right(800);
        return false;
    }
    return true;
}

QJsonObject probe(const QString &ffprobe, const QStringList &input) {
    QByteArray json;
    QStringList args{"-v", "error", "-show_format", "-show_streams", "-of", "json"};
    // ffprobe takes the input without -i.
    QStringList in = input;
    in.removeAll("-i");
    if (!run(ffprobe, args + in, &json))
        return {};
    return QJsonDocument::fromJson(json).object();
}

double frameRate(const QJsonObject &probe) {
    for (const auto s : probe["streams"].toArray()) {
        const auto o = s.toObject();
        if (o["codec_type"] == "video") {
            const auto parts = o["avg_frame_rate"].toString().split('/');
            if (parts.size() == 2 && parts[1].toDouble() > 0)
                return parts[0].toDouble() / parts[1].toDouble();
        }
    }
    return 60;
}

QString mb(qint64 bytes) {
    return QString::number(bytes / 1e6, 'f', 1) + " Mo";
}

int pack(const QCommandLineParser &cli, const QStringList &pos) {
    const QString source = QFileInfo(pos.value(1)).absoluteFilePath();
    if (!QFileInfo(source).isFile())
        return failWith("clip introuvable : " + pos.value(1));
    QString dest = pos.value(2);
    if (dest.isEmpty())
        dest = QFileInfo(source).dir().filePath(QFileInfo(source).completeBaseName() + ".cfclip");
    if (QFileInfo::exists(dest))
        return failWith("le fichier existe déjà : " + dest);
    const QString ffmpeg = tool(cli.value("ffmpeg"), "ffmpeg"),
                  ffprobe = tool(cli.value("ffmpeg"), "ffprobe");
    if (ffmpeg.isEmpty() || ffprobe.isEmpty())
        return failWith("ffmpeg ou ffprobe introuvable (PATH ou --ffmpeg).");

    cf::archive::PackOptions o;
    o.codec = cli.value("codec");
    if (o.codec != "av1" && o.codec != "hevc")
        return failWith("--codec doit valoir av1 ou hevc.");
    if (cli.isSet("quality"))
        o.quality = cli.value("quality").toInt();
    if (cli.isSet("preset"))
        o.preset = cli.value("preset").toInt();
    QByteArray list;
    QString error;
    if (!run(ffmpeg, {"-hide_banner", "-encoders"}, &list, &error))
        return failWith("liste des encodeurs illisible : " + error);
    const QStringList available = cf::archive::availableEncoders(QString::fromUtf8(list));
    // Hardware first; an encoder that FFmpeg lists but that this PC cannot open is skipped.
    QStringList candidates = cli.isSet("encoder") ? QStringList{cli.value("encoder")}
                                                  : cf::archive::usableCandidates(o.codec, available);
    QString encoder;
    for (const auto &name : candidates)
        if (available.contains(name) && run(ffmpeg, cf::archive::encoderTestArguments(name, source))) {
            encoder = name;
            break;
        }
    if (encoder.isEmpty())
        return failWith("aucun encodeur " + o.codec + " utilisable avec ce FFmpeg sur ce PC.");
    const bool opus = available.contains("libopus");

    const QStringList input = cf::archive::inputArguments(source, &error);
    if (input.isEmpty())
        return failWith(error);
    const QJsonObject before = probe(ffprobe, input);
    if (before.isEmpty())
        return failWith("vidéo illisible : " + source);
    o.frameRate = frameRate(before);
    const double duration = before["format"].toObject()["duration"].toString().toDouble();

    const QString temp = QFileInfo(dest).absoluteDir().filePath(
        ".cfclip-" + QUuid::createUuid().toString(QUuid::Id128) + ".mkv");
    out << "Encodage " << encoder
        << (cf::archive::isHardwareEncoder(encoder) ? " (carte graphique)" : " (processeur)") << ", qualité "
        << (o.quality >= 0 ? o.quality : cf::archive::defaultQuality(encoder)) << "…" << Qt::endl;
    QElapsedTimer timer;
    timer.start();
    if (!run(ffmpeg, cf::archive::packArguments(input, temp, o, encoder, opus), nullptr, &error)) {
        QFile::remove(temp);
        return failWith("encodage impossible : " + error);
    }
    const double seconds = timer.elapsed() / 1000.0;

    QJsonObject meta{
        {"app", "ClipForge"},
        {"source", cf::archive::sourceMetadata(source, before)},
        {"encoding",
         QJsonObject{{"encoder", encoder},
                     {"quality", o.quality >= 0 ? o.quality : cf::archive::defaultQuality(encoder)},
                     {"audio", opus ? QString("opus %1k").arg(o.audioKbps) : "copy"}}},
        {"created", QFileInfo(source).lastModified().toUTC().toString(Qt::ISODate)}};
    if (cli.isSet("game"))
        meta["game"] = cli.value("game");
    const bool written = cf::archive::write(temp, meta, dest, &error);
    QFile::remove(temp);
    if (!written)
        return failWith(error);
    // A clip that FFprobe cannot open, or that lost time, is removed: the original stays the reference.
    const QJsonObject after = probe(ffprobe, cf::archive::inputArguments(dest));
    const double packed = after["format"].toObject()["duration"].toString().toDouble();
    if (after.isEmpty() || std::abs(packed - duration) > 0.25) {
        QFile::remove(dest);
        return failWith(QString("vérification ratée (durée %1 s au lieu de %2 s), clip supprimé.")
                            .arg(packed, 0, 'f', 2)
                            .arg(duration, 0, 'f', 2));
    }
    const qint64 a = QFileInfo(source).size(), b = QFileInfo(dest).size();
    out << QFileInfo(dest).fileName() << " : " << mb(a) << " -> " << mb(b) << " ("
        << QString::number(100.0 * b / a, 'f', 1) << " % de l'original), encodé en "
        << QString::number(seconds, 'f', 1) << " s." << Qt::endl;
    return 0;
}

int mp4(const QCommandLineParser &cli, const QStringList &pos) {
    const QString source = pos.value(1);
    QString dest = pos.value(2);
    if (dest.isEmpty())
        dest = QFileInfo(source).dir().filePath(QFileInfo(source).completeBaseName() + ".mp4");
    if (QFileInfo::exists(dest))
        return failWith("le fichier existe déjà : " + dest);
    const QString ffmpeg = tool(cli.value("ffmpeg"), "ffmpeg");
    if (ffmpeg.isEmpty())
        return failWith("ffmpeg introuvable (PATH ou --ffmpeg).");
    QString error;
    const QStringList input = cf::archive::inputArguments(source, &error);
    if (input.isEmpty())
        return failWith(error);
    const int crf = cli.isSet("copy") ? -1 : cli.value("quality").toInt();
    // Written under a temporary name and renamed when FFmpeg succeeds, like the editor's exports.
    const QString temp = QFileInfo(dest).absoluteDir().filePath(
        ".cfclip-" + QUuid::createUuid().toString(QUuid::Id128) + ".mp4");
    if (!run(ffmpeg, cf::archive::mp4Arguments(input, temp, crf), nullptr, &error) ||
        !QFile::rename(temp, dest)) {
        QFile::remove(temp);
        return failWith("export MP4 impossible : " + error);
    }
    out << dest << " (" << mb(QFileInfo(dest).size()) << ")" << Qt::endl;
    return 0;
}

int info(const QStringList &pos) {
    QString error;
    const auto i = cf::archive::read(pos.value(1), &error);
    if (!i)
        return failWith(error);
    out << "Format .cfclip v" << i->version << ", vidéo " << mb(i->payloadSize) << " à l'octet "
        << i->payloadOffset << ", informations " << i->metadataSize << " octets" << Qt::endl;
    out << QJsonDocument(i->metadata).toJson(QJsonDocument::Indented);
    return 0;
}
} // namespace

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName("cfclip");
    QCommandLineParser cli;
    cli.setApplicationDescription("Prototype du format de clip ClipForge (.cfclip).");
    cli.addHelpOption();
    cli.addPositionalArgument("commande", "pack, mp4, info, verify ou extract");
    cli.addOptions({{"codec", "av1 (défaut) ou hevc.", "codec", "av1"},
                    {"encoder", "Encodeur FFmpeg imposé (ex. hevc_amf, av1_nvenc).", "nom"},
                    {"quality", "Qualité constante (pack : CRF/CQ ; mp4 : CRF H.264).", "n", "18"},
                    {"preset", "Préréglage des encodeurs logiciels.", "n"},
                    {"game", "Jeu enregistré dans le clip.", "nom"},
                    {"copy", "mp4 : copie AV1/HEVC + Opus sans réencoder."},
                    {"ffmpeg", "Dossier contenant ffmpeg et ffprobe.", "dossier"}});
    cli.process(app);
    const QStringList pos = cli.positionalArguments();
    const QString command = pos.value(0);
    if (command == "pack" && pos.size() >= 2) {
        // pack's own default quality depends on the encoder: --quality only applies when given.
        return pack(cli, pos);
    }
    if (command == "mp4" && pos.size() >= 2)
        return mp4(cli, pos);
    if (command == "info" && pos.size() == 2)
        return info(pos);
    QString error;
    if (command == "verify" && pos.size() == 2) {
        if (!cf::archive::verify(pos[1], &error))
            return failWith(error);
        out << "OK : la vidéo correspond à son empreinte." << Qt::endl;
        return 0;
    }
    if (command == "extract" && pos.size() == 3) {
        if (!cf::archive::extractPayload(pos[1], pos[2], &error))
            return failWith(error);
        out << pos[2] << Qt::endl;
        return 0;
    }
    cli.showHelp(1);
}
