#pragma once
#include <QString>
#include <QStringList>
#include <atomic>
namespace cf::archive {
// Turns a saved MP4 replay into a .cfclip, and a .cfclip back into an MP4. Blocking: ClipPacker runs these on
// its own thread; the tests call them directly.
struct PackRequest {
    QString source;      // the MP4 written by the replay
    QString destination; // the .cfclip to create (must not exist)
    QString game;
    QString ffmpeg, ffprobe;
    QString tempDir;              // where the intermediate .mkv is written
    bool highCompression = false; // AV1 re-encode; otherwise the video and sound are kept as they are
    QString av1Encoder;           // chosen by findAv1Encoder(); empty = none usable (falls back to a copy)
    bool opus = true;             // FFmpeg has libopus (AV1 mode); otherwise the sound is copied
    int threads = 0;              // software encoder threads; 0 = encoder default
};
struct PackResult {
    bool ok = false;
    QString archive, error, encoder; // encoder: "copy" or the AV1 encoder used
    qint64 before = 0, after = 0;    // file sizes
    QString note;                    // set when AV1 was asked for but the clip was only copied
};

// Runs a program and waits for it; returns false on a start failure, a non-zero exit or a cancel.
bool runTool(const QString &program, const QStringList &args, QByteArray *out = nullptr,
             QString *error = nullptr, const std::atomic_bool *cancel = nullptr, bool lowPriority = false);
// Best AV1 encoder that really opens on this PC (graphics card first), tried on `sample`, or an empty string.
QString findAv1Encoder(const QString &ffmpeg, const QString &sample);
PackResult packClip(const PackRequest &request, const std::atomic_bool *cancel = nullptr);
// Re-encodes any clip (.cfclip included) to an H.264/AAC MP4 written under a temporary name, then renamed.
bool exportMp4(const QString &ffmpeg, const QString &source, const QString &destination,
               QString *error = nullptr, const std::atomic_bool *cancel = nullptr);
} // namespace cf::archive
