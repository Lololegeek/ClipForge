#pragma once
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QStringList>
#include <cmath>
namespace cf::testmedia {
// The FFmpeg the app ships (dist/ClipForge/tools), so the tests exercise it; otherwise the one on PATH.
inline QString tool(const QString &name) {
    const QString packaged = QCoreApplication::applicationDirPath() + "/tools/" + name + ".exe";
    return QFile::exists(packaged) ? packaged : QStandardPaths::findExecutable(name);
}

// FFmpeg input arguments for a moving gradient and a tone, written as raw files: ClipForge's trimmed
// FFmpeg has no lavfi test sources. Empty when the files cannot be written.
inline QStringList inputs(const QDir &dir, int width, int height, int fps, int seconds) {
    constexpr int rate = 48000;
    QFile video(dir.filePath("source.yuv")), audio(dir.filePath("source.pcm"));
    if (!video.open(QIODevice::WriteOnly) || !audio.open(QIODevice::WriteOnly))
        return {};
    const QByteArray chroma(width * height / 2, '\x80'); // yuv420p: two quarter-size planes
    QByteArray luma(width * height, '\0');
    for (int frame = 0; frame < fps * seconds; ++frame) {
        for (int y = 0; y < height; ++y)
            for (int x = 0; x < width; ++x)
                luma[y * width + x] = char((x + y + frame * 4) & 255);
        video.write(luma);
        video.write(chroma);
    }
    QByteArray tone;
    for (int i = 0; i < rate * seconds; ++i) {
        const auto sample = qint16(8000 * std::sin(2 * 3.14159265358979 * 440 * i / rate));
        tone.append(char(sample & 255)).append(char((sample >> 8) & 255));
    }
    audio.write(tone);
    return {"-f", "rawvideo", "-pix_fmt", "yuv420p",
            "-s", QString("%1x%2").arg(width).arg(height),
            "-r", QString::number(fps), "-i", video.fileName(),
            "-f", "s16le", "-ar", QString::number(rate), "-ac", "1", "-i", audio.fileName()};
}
} // namespace cf::testmedia
