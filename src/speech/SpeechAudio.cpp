#include "SpeechAudio.h"
#include "export/ClipInput.h"
#include <QDir>
#include <QFile>
#include <QtEndian>
#include <algorithm>
#include <cstdlib>
#include <limits>
namespace cf {
namespace {
constexpr qint64 kLongest = 28 * kSpeechRate, kShortest = 14 * kSpeechRate;
constexpr qint64 kQuiet = kSpeechRate / 5; // the pause looked for lasts 200 ms
constexpr int kSilence = 100;              // about -50 dB: nobody is speaking
QByteArray wavHeader(quint32 bytes) {
    QByteArray h = "RIFF....WAVEfmt ................data....";
    h.resize(44);
    const auto put32 = [&](int at, quint32 v) { qToLittleEndian(v, h.data() + at); };
    const auto put16 = [&](int at, quint16 v) { qToLittleEndian(v, h.data() + at); };
    put32(4, 36 + bytes);
    put32(16, 16);
    put16(20, 1);
    put16(22, 1);
    put32(24, kSpeechRate);
    put32(28, kSpeechRate * 2);
    put16(32, 2);
    put16(34, 16);
    memcpy(h.data() + 36, "data", 4);
    put32(40, bytes);
    return h;
}
// Where to cut a buffer that goes on after its end: the middle of its quietest moment, not too early.
qint64 quietestCut(const qint16 *samples, qint64 count) {
    qint64 best = count, sum = 0, least = std::numeric_limits<qint64>::max();
    for (qint64 i = kShortest; i < count; ++i) {
        sum += std::abs(int(samples[i]));
        if (i < kShortest + kQuiet)
            continue;
        sum -= std::abs(int(samples[i - kQuiet]));
        if (sum < least) {
            least = sum;
            best = i - kQuiet / 2;
        }
    }
    return best;
}
} // namespace
QStringList speechAudioArguments(const QString &source, const QVector<int> &tracks, double from, double to,
                                 const QString &output) {
    QStringList args{"-v", "error", "-nostdin", "-y", "-ss", QString::number(from, 'f', 3), "-t",
                     QString::number(to - from, 'f', 3), "-i", source};
    QString filter, labels;
    for (qsizetype i = 0; i < tracks.size(); ++i) {
        // first_pts keeps the times right when a track starts after the video.
        filter += QString("[0:a:%1]aresample=%2:async=1:first_pts=0[t%3];").arg(tracks[i]).arg(kSpeechRate).arg(i);
        labels += QString("[t%1]").arg(i);
    }
    filter += labels + (tracks.size() > 1 ? QString("amix=inputs=%1:duration=longest:normalize=0[out]").arg(tracks.size())
                                          : QString("anull[out]"));
    args << "-filter_complex" << filter << "-map" << "[out]" << "-ac" << "1" << "-ar" << QString::number(kSpeechRate)
         << "-c:a" << "pcm_s16le" << "-f" << "s16le" << output;
    return withInput(args, source);
}
QVector<SpeechPart> cutSpeech(const QString &raw, const QString &folder, const std::function<bool()> &stopped) {
    QVector<SpeechPart> parts;
    QFile sound(raw);
    if (!sound.open(QIODevice::ReadOnly))
        return parts;
    qint64 at = 0;
    while (!(stopped && stopped())) {
        sound.seek(at * 2);
        const QByteArray data = sound.read(kLongest * 2);
        const auto *samples = reinterpret_cast<const qint16 *>(data.constData());
        qint64 count = data.size() / 2;
        if (count < kSpeechRate / 10)
            break;
        if (!sound.atEnd())
            count = quietestCut(samples, count);
        if (std::any_of(samples, samples + count, [](qint16 s) { return std::abs(int(s)) > kSilence; })) {
            const SpeechPart part{QString("part%1.wav").arg(parts.size()), double(at) / kSpeechRate};
            QFile wav(QDir(folder).filePath(part.name));
            if (!wav.open(QIODevice::WriteOnly) || wav.write(wavHeader(quint32(count * 2))) != 44 ||
                wav.write(data.constData(), count * 2) != count * 2)
                return {};
            parts << part;
        }
        at += count;
    }
    return parts;
}
} // namespace cf
