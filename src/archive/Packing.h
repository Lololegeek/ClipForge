#pragma once
#include <QJsonObject>
#include <QString>
#include <QStringList>
namespace cf::archive {
// How a saved MP4 replay is re-encoded into a .cfclip payload.
struct PackOptions {
    QString codec = "av1"; // "av1" or "hevc"
    QString encoder;       // FFmpeg encoder name; empty = best available for the codec
    int quality = -1;      // encoder-specific constant-quality value; -1 = calibrated default
    int preset = -1;       // software encoders only; -1 = default
    int audioKbps = 128;   // per audio track, Opus
    int keyframeSeconds = 5;
    double frameRate = 60; // of the source, for the keyframe interval
    int threads = 0;       // software encoders: threads to use, 0 = all (leave some to a running game)
};

// Encoders tried for each codec, hardware first. Software encoders run at low priority in the background.
QStringList encoderCandidates(const QString &codec);
// Names listed by `ffmpeg -hide_banner -encoders`.
QStringList availableEncoders(const QString &ffmpegEncodersOutput);
// First candidate that FFmpeg lists, or an empty string. FFmpeg builds list hardware encoders that the PC may
// not have (av1_nvenc on a Radeon, for example): check the choice with encoderTestArguments() and move on to
// the next candidate when the test fails.
QString pickEncoder(const QString &codec, const QStringList &available);
QStringList usableCandidates(const QString &codec, const QStringList &available);
// Arguments after "ffmpeg": encodes the first frames of `sample` (a real clip, so the frame size is one the
// encoder must accept) to nothing. Exit code 0 means the encoder really opens on this PC. No lavfi source:
// the FFmpeg shipped with ClipForge is built without libavdevice.
QStringList encoderTestArguments(const QString &encoder, const QString &sample);
bool isHardwareEncoder(const QString &encoder);
// Default constant-quality value per encoder. Software values come from docs/research/CFCLIP.md (same
// SSIM as the original replay on the test scenes); hardware values are starting points to calibrate.
int defaultQuality(const QString &encoder);

// Arguments after "ffmpeg": re-encode `input` (from inputArguments()) into a Matroska file.
// Keeps every audio track (mix, game, microphone) as Opus, or copies them if libopus is missing.
QStringList packArguments(const QStringList &input, const QString &destination, const PackOptions &options,
                          const QString &encoder, bool opus);
// Arguments after "ffmpeg": a shareable MP4 (H.264 + AAC) from any clip, .cfclip included.
// crf < 0 copies the streams instead (AV1/HEVC + Opus in MP4: smaller, but not every app plays it).
QStringList mp4Arguments(const QStringList &input, const QString &destination, int crf = 18);
// Metadata recorded about the original replay, from `ffprobe -show_format -show_streams -of json`.
QJsonObject sourceMetadata(const QString &sourcePath, const QJsonObject &probe);
} // namespace cf::archive
