#include "archive/Packing.h"
#include "archive/ClipArchive.h"
#include <QFileInfo>
#include <QJsonArray>
#include <QRegularExpression>
#include <cmath>
namespace cf::archive {
QStringList encoderCandidates(const QString &codec) {
    if (codec == "hevc")
        return {"hevc_nvenc", "hevc_amf", "hevc_qsv", "libx265"};
    // AV1 hardware encoding needs an RTX 40/50, a Radeon RX 7000/9000 or an Intel Arc; an RX 6600 only
    // decodes AV1, so it falls through to SVT-AV1 on the processor.
    return {"av1_nvenc", "av1_amf", "av1_qsv", "libsvtav1", "libaom-av1"};
}

QStringList availableEncoders(const QString &text) {
    // Lines look like " V....D libsvtav1            SVT-AV1 ...": flags, then the name.
    static const QRegularExpression line(R"(^\s*[VAS][\.A-Z]{5}\s+(\S+))",
                                         QRegularExpression::MultilineOption);
    QStringList names;
    for (auto it = line.globalMatch(text); it.hasNext();)
        names << it.next().captured(1);
    return names;
}

QString pickEncoder(const QString &codec, const QStringList &available) {
    for (const auto &name : encoderCandidates(codec))
        if (available.contains(name))
            return name;
    return {};
}

QStringList usableCandidates(const QString &codec, const QStringList &available) {
    QStringList names;
    for (const auto &name : encoderCandidates(codec))
        if (available.contains(name))
            names << name;
    return names;
}

QStringList encoderTestArguments(const QString &encoder, const QString &sample) {
    QStringList a{"-v", "error", "-nostdin"};
    a << inputArguments(sample);
    a << "-map" << "0:v:0" << "-frames:v" << "5" << "-an" << "-c:v" << encoder << "-pix_fmt" << "yuv420p"
      << "-f" << "null" << "-";
    return a;
}

bool isHardwareEncoder(const QString &encoder) {
    return encoder.endsWith("_nvenc") || encoder.endsWith("_amf") || encoder.endsWith("_qsv");
}

int defaultQuality(const QString &encoder) {
    if (encoder == "libsvtav1")
        return 34;
    if (encoder == "libaom-av1")
        return 34;
    if (encoder == "libx265")
        return 24;
    if (encoder.startsWith("av1_"))
        return 34; // NVENC -cq / AMF -qp / QSV -global_quality, to calibrate on real clips
    return 26;     // HEVC hardware, to calibrate on real clips
}

QStringList packArguments(const QStringList &input, const QString &destination, const PackOptions &o,
                          const QString &encoder, bool opus) {
    const int q = o.quality >= 0 ? o.quality : defaultQuality(encoder);
    const QString qs = QString::number(q);
    QStringList a{"-v", "error", "-nostdin", "-y"};
    a << input;
    a << "-map" << "0:v:0" << "-map" << "0:a?" << "-map_metadata" << "0" << "-c:v" << encoder;
    if (encoder == "libsvtav1") {
        a << "-crf" << qs << "-preset" << QString::number(o.preset >= 0 ? o.preset : 8);
        if (o.threads > 0)
            a << "-svtav1-params" << QString("lp=%1").arg(o.threads);
    } else if (encoder == "libaom-av1") {
        a << "-crf" << qs << "-b:v" << "0" << "-cpu-used" << QString::number(o.preset >= 0 ? o.preset : 6)
          << "-row-mt" << "1";
        if (o.threads > 0)
            a << "-threads" << QString::number(o.threads);
    } else if (encoder == "libx265") {
        a << "-crf" << qs << "-preset" << (o.preset >= 0 ? QString::number(o.preset) : QString("fast"))
          << "-x265-params"
          << (o.threads > 0 ? QString("log-level=error:pools=%1").arg(o.threads) : "log-level=error");
    } else if (encoder.endsWith("_nvenc")) {
        a << "-rc" << "vbr" << "-cq" << qs << "-b:v" << "0" << "-preset" << "p6" << "-tune" << "hq";
    } else if (encoder.endsWith("_amf")) {
        a << "-rc" << "cqp" << "-qp_i" << qs << "-qp_p" << qs << "-quality" << "quality";
    } else if (encoder.endsWith("_qsv")) {
        a << "-global_quality" << qs << "-preset" << "slower";
    }
    // The replay is 8-bit 4:2:0; a keyframe every few seconds keeps seeking quick in the editor.
    a << "-pix_fmt" << "yuv420p" << "-g"
      << QString::number(std::max(1, int(std::lround(o.frameRate * o.keyframeSeconds))));
    if (opus)
        a << "-c:a" << "libopus" << "-b:a" << QString("%1k").arg(o.audioKbps) << "-vbr" << "on";
    else
        a << "-c:a" << "copy";
    a << "-f" << "matroska" << destination;
    return a;
}

QStringList mp4Arguments(const QStringList &input, const QString &destination, int crf) {
    QStringList a{"-v", "error", "-nostdin", "-y"};
    a << input;
    a << "-map" << "0:v:0" << "-map" << "0:a?" << "-map_metadata" << "0";
    if (crf < 0)
        a << "-c" << "copy";
    else
        a << "-c:v" << "libx264" << "-crf" << QString::number(crf) << "-preset" << "medium" << "-pix_fmt"
          << "yuv420p" << "-c:a" << "aac" << "-b:a" << "192k";
    a << "-movflags" << "+faststart" << "-f" << "mp4" << destination;
    return a;
}

QJsonObject sourceMetadata(const QString &sourcePath, const QJsonObject &probe) {
    const QFileInfo f(sourcePath);
    const auto format = probe["format"].toObject();
    QJsonObject s{{"name", f.fileName()},
                  {"size", f.size()},
                  {"modified", f.lastModified().toUTC().toString(Qt::ISODate)},
                  {"duration", format["duration"].toString().toDouble()},
                  {"bitRate", format["bit_rate"].toString().toLongLong()}};
    QJsonArray streams;
    for (const auto value : probe["streams"].toArray()) {
        const auto st = value.toObject();
        QJsonObject entry{{"type", st["codec_type"]}, {"codec", st["codec_name"]}};
        if (st["codec_type"] == "video") {
            entry["width"] = st["width"];
            entry["height"] = st["height"];
            entry["frameRate"] = st["avg_frame_rate"];
        } else if (st["codec_type"] == "audio") {
            entry["channels"] = st["channels"];
        }
        streams.append(entry);
    }
    s["streams"] = streams;
    return s;
}
} // namespace cf::archive
