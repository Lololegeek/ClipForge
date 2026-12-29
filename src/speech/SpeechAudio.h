#pragma once
#include <QString>
#include <QStringList>
#include <QVector>
#include <functional>
namespace cf {
constexpr int kSpeechRate = 16000; // what the model listens to: 16 kHz, one channel, 16 bits
// FFmpeg arguments that write the wanted audio tracks, mixed, between two moments of a video.
QStringList speechAudioArguments(const QString &source, const QVector<int> &tracks, double from, double to,
                                 const QString &output);
struct SpeechPart {
    QString name;     // of the WAV file
    double start = 0; // seconds from the beginning of the sound
};
// Cuts the raw sound into WAV files of less than half a minute, in the quietest moments so that no word is split:
// the time to transcribe then grows with the length, and progress is known. Silent parts are left out.
QVector<SpeechPart> cutSpeech(const QString &raw, const QString &folder, const std::function<bool()> &stopped = {});
} // namespace cf
