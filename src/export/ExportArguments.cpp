#include "ExportArguments.h"
#include "ClipInput.h"
#include <algorithm>
namespace cf {
namespace {
bool animated(const ExportOptions &o) {
    return o.format == "gif" || o.format == "webp";
}
struct Budget {
    int height = 0, kbps = 0; // 0 = source height, constant quality
};
Budget budgetOf(const EditProject &p, const ExportOptions &o) {
    Budget b{o.height, 0};
    if (o.maxMB <= 0 || animated(o))
        return b;
    // Single pass under a size cap: 4 % container margin, 128 kbit/s for audio.
    const double seconds = std::max(0.5, p.length());
    b.kbps = std::max(150, int(o.maxMB * 8192 * 0.96 / seconds) - (p.hasAudio ? 128 : 0));
    if (b.kbps < 1500 && (b.height == 0 || b.height > 480))
        b.height = 480;
    else if (b.kbps < 3500 && (b.height == 0 || b.height > 720))
        b.height = 720;
    return b;
}
QString number(double v, int digits = 6) {
    return QString::number(v, 'f', digits);
}
QString rangeOf(const Segment &s) {
    return QString("start=%1:end=%2").arg(number(s.in), number(s.out));
}
// Punch-in: the enlarged picture slides under the original frame. The editor previews the same curve (zoom.js).
QString zoomFilter(const Segment &s, const QString &id) {
    const double length = (s.out - s.in) / s.speed, ramp = std::min(0.25, length / 3);
    const QString ease = QString("st(0,min(1,max(0,t/%1)));st(1,min(1,max(0,(%2-t)/%1)));"
                                 "st(2,1+%3*ld(0)*ld(0)*(3-2*ld(0))*ld(1)*ld(1)*(3-2*ld(1)))")
                             .arg(number(ramp), number(length), number(s.zoom - 1));
    return QString(",split[zb%1][zs%1];[zs%1]scale=w='%2;2*trunc(iw*ld(2)/2)':h='%2;2*trunc(ih*ld(2)/2)':eval=frame[zz%1];"
                   "[zb%1][zz%1]overlay=x='(W-w)*%3':y='(H-h)*%4':eval=frame")
        .arg(id, ease, number(s.zoomX), number(s.zoomY));
}
QString videoPart(const Segment &s, const QString &id, int fps) {
    return QString("[0:v]trim=%1,setpts=(PTS-STARTPTS)/%2,fps=%3,setsar=1").arg(rangeOf(s), QString::number(s.speed, 'g', 8)).arg(fps) +
           (s.zoom > 1 ? zoomFilter(s, id) : QString()) + "[v" + id + "]";
}
QString tempoOf(double speed) {
    if (speed < 0.5)
        return "atempo=0.5,atempo=" + QString::number(speed / 0.5);
    if (speed > 2)
        return "atempo=2,atempo=" + QString::number(speed / 2);
    return "atempo=" + QString::number(speed, 'g', 8);
}
QStringList audioPart(const EditProject &p, const Segment &s, const QString &id) {
    const QString volume = QString::number(p.volume);
    if (!p.separateAudio())
        return {QString("[0:a:0]atrim=%1,asetpts=PTS-STARTPTS,%2,volume=%3[a%4]").arg(rangeOf(s), tempoOf(s.speed), volume, id)};
    // Rebuild the mix from the separate tracks so each keeps its own level.
    struct Track {
        const char *name;
        double level;
    };
    QVector<Track> tracks{{"ag", p.gameVolume}, {"am", p.micVolume}};
    if (p.separateVoice())
        tracks << Track{"av", p.voiceVolume};
    QStringList out;
    QString inputs;
    for (qsizetype i = 0; i < tracks.size(); ++i) {
        const QString label = QString("[%1%2]").arg(tracks[i].name, id);
        out << QString("[0:a:%1]atrim=%2,asetpts=PTS-STARTPTS,volume=%3").arg(i + 1).arg(rangeOf(s)).arg(tracks[i].level) + label;
        inputs += label;
    }
    out << inputs + QString("amix=inputs=%1:duration=longest:normalize=0,%2,volume=%3[a%4]")
                        .arg(tracks.size())
                        .arg(tempoOf(s.speed), volume, id);
    return out;
}
// Crop, then the optional 9:16 centre-crop, then scaling: applied once on the concatenated stream.
QString framing(const EditProject &p, const ExportOptions &o, int height) {
    QString post;
    if (p.cropped())
        post += QString(",crop=trunc(iw*%3/2)*2:trunc(ih*%4/2)*2:iw*%1:ih*%2")
                    .arg(number(p.cropX), number(p.cropY), number(p.cropW), number(p.cropH));
    if (o.vertical)
        post += ",crop=trunc(min(iw\\,ih*9/16)/2)*2:trunc(min(ih\\,iw*16/9)/2)*2";
    if (height > 0)
        post += QString(",scale=-2:%1:flags=lanczos").arg(height);
    return post;
}
// Stream copy: starts on the keyframe before the cut, 2 s earlier at most in a ClipForge clip.
QStringList losslessArguments(const EditProject &p, const QString &dest) {
    const auto &s = p.segments.first();
    QStringList a{"-v", "error", "-nostdin", "-y", "-ss", number(s.in, 3), "-to", number(s.out, 3)};
    a << withInput({"-i", p.source}, p.source);
    a << "-map" << "0:v:0" << "-map" << "0:a:0?" << "-c" << "copy" << "-avoid_negative_ts" << "make_zero" << "-movflags"
      << "+faststart" << "-progress" << "pipe:1" << dest;
    return a;
}
} // namespace

QSize exportSize(const EditProject &p, const ExportOptions &o) {
    const auto even = [](double v) { return std::max(2, 2 * int(v / 2)); };
    int w = even((p.frame.isEmpty() ? 1920 : p.frame.width()) * p.cropW);
    int h = even((p.frame.isEmpty() ? 1080 : p.frame.height()) * p.cropH);
    if (o.vertical) {
        const int cw = even(std::min(double(w), h * 9.0 / 16)), ch = even(std::min(double(h), w * 16.0 / 9));
        w = cw;
        h = ch;
    }
    if (const int height = budgetOf(p, o).height; height > 0)
        return {2 * int(double(w) * height / h / 2 + 0.5), height};
    return {w, h};
}
QStringList exportArguments(const EditProject &p, const QString &dest, const ExportOptions &o) {
    if (o.codec == "copy")
        return losslessArguments(p, dest);
    const bool audio = p.hasAudio && !animated(o);
    const Budget budget = budgetOf(p, o);
    QStringList a{"-v", "error", "-nostdin", "-y"};
    a << withInput({"-i", p.source}, p.source);
    int inputs = 1, watermark = 0, captions = 0;
    if (!o.watermark.isEmpty()) {
        a << "-i" << o.watermark;
        watermark = inputs++;
    }
    if (!o.captions.isEmpty()) {
        a << "-f" << "concat" << "-safe" << "0" << "-i" << o.captions;
        captions = inputs++;
    }
    QStringList filters;
    QString joins;
    for (qsizetype i = 0; i < p.segments.size(); ++i) {
        const QString id = QString::number(i);
        filters << videoPart(p.segments[i], id, o.fps);
        joins += "[v" + id + "]";
        if (audio) {
            filters << audioPart(p, p.segments[i], id);
            joins += "[a" + id + "]";
        }
    }
    filters << joins + QString("concat=n=%1:v=1:a=%2[c]").arg(p.segments.size()).arg(audio ? 1 : 0) +
                   (audio ? (o.normalize ? "[an];[an]loudnorm=I=-16:TP=-1.5:LRA=11[a]" : "[a]") : "");
    QString picture = "[c]null" + framing(p, o, budget.height);
    if (captions) {
        filters << QString("[%1:v]format=rgba[tx]").arg(captions) << picture + "[pt]";
        picture = "[pt][tx]overlay=0:0:format=auto:eof_action=repeat";
    }
    if (watermark) {
        // The badge is drawn for a 1080p frame (1920 for 9:16); scale it with the output height.
        const double factor = std::clamp(exportSize(p, o).height() / (o.vertical ? 1920.0 : 1080.0), 0.25, 3.0);
        const QString x = (o.watermarkCorner % 2 == 0) ? "W*0.02" : "W-w-W*0.02";
        const QString y = (o.watermarkCorner < 2) ? "H*0.03" : "H-h-H*0.03";
        filters << QString("[%1:v]format=rgba,scale=trunc(iw*%2/2)*2:-2[wm]").arg(watermark).arg(factor, 0, 'f', 4) << picture + "[b]";
        picture = QString("[b][wm]overlay=%1:%2:format=auto").arg(x, y);
    }
    if (o.format == "gif")
        picture += ",split[g1][g2];[g1]palettegen=stats_mode=diff[pal];[g2][pal]paletteuse=dither=bayer:bayer_scale=4";
    filters << picture + "[v]";
    a << "-filter_complex" << filters.join(';') << "-map" << "[v]";
    if (o.format == "gif") {
        a << "-loop" << "0";
    } else if (o.format == "webp") {
        a << "-c:v" << "libwebp_anim" << "-quality" << "70" << "-compression_level" << "4" << "-loop" << "0";
    } else {
        const int kbps = budget.kbps;
        if (audio)
            a << "-map" << "[a]" << "-c:a" << "aac" << "-b:a" << (kbps ? "128k" : "192k");
        a << "-c:v" << (o.codec == "hevc" ? "libx265" : "libx264") << "-preset" << "fast";
        if (kbps)
            a << "-b:v" << QString("%1k").arg(kbps) << "-maxrate" << QString("%1k").arg(kbps * 3 / 2) << "-bufsize"
              << QString("%1k").arg(kbps * 2);
        else
            a << "-crf" << QString::number(o.crf);
        a << "-pix_fmt" << "yuv420p" << "-threads" << "4" << "-movflags" << "+faststart";
        if (o.codec == "hevc")
            // hvc1: iPhones and Macs refuse HEVC under FFmpeg's default name, hev1.
            a << "-tag:v" << "hvc1" << "-x265-params" << "pools=4:frame-threads=2";
    }
    a << "-progress" << "pipe:1" << dest;
    return a;
}
} // namespace cf
