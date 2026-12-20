#pragma once
#include <QIODevice>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <optional>
namespace cf::archive {
// .cfclip: ClipForge's own clip file (R&D, format version 1).
//
// Layout, little-endian:
//   [header, 64 bytes] [payload] [metadata, UTF-8 JSON]
//
// The payload is a standard Matroska file (AV1 or HEVC video, Opus audio), so FFmpeg, FFprobe and the
// Qt Multimedia player decode it without a custom codec. The size saving comes from the video codec and
// the constant-quality rate control (see docs/research/CFCLIP.md), not from the envelope: the envelope adds
// what an MP4 cannot carry cleanly, such as the game, the source clip, the edits and a payload checksum.
//
// Header:
//   0  8  magic 0x89 'C' 'F' 'C' 'L' 'I' 'P' 0x1A
//   8  2  format version (1)
//   10 2  header size (64)
//   12 4  flags (bit 0: payload SHA-256 in the metadata)
//   16 8  payload offset
//   24 8  payload size
//   32 8  metadata offset
//   40 4  metadata size
//   44 4  payload kind, FourCC "MKV "
//   48 12 reserved, zero
//   60 4  CRC-32 (IEEE) of bytes 0 to 59
inline constexpr char kMagic[] = "\x89"
                                 "CFCLIP"
                                 "\x1A"; // 8 bytes + the terminating zero, which is not written
inline constexpr quint16 kVersion = 1;
inline constexpr int kHeaderSize = 64;
inline constexpr quint32 kFlagPayloadHash = 1;
inline constexpr char kSuffix[] = "cfclip";
// The metadata stays small: it holds text, not pictures or video.
inline constexpr qint64 kMaxMetadata = 4 * 1024 * 1024;

struct Info {
    quint16 version = 0;
    quint32 flags = 0;
    qint64 payloadOffset = 0, payloadSize = 0;
    qint64 metadataOffset = 0, metadataSize = 0;
    QJsonObject metadata;
};

quint32 crc32(const QByteArray &data);
bool isArchivePath(const QString &path);
// Where a replay's .cfclip goes: same folder, same name ("Replay 21-03.mp4" -> "Replay 21-03.cfclip").
QString archivePathFor(const QString &source);
// Reads and checks the header and the metadata. The payload is not hashed here: use verify() for that.
std::optional<Info> read(const QString &path, QString *error = nullptr);
// Wraps an existing Matroska file. Streams it once, writes its SHA-256 into the metadata, and writes the
// archive under a temporary name that is renamed only when complete. Refuses to overwrite.
bool write(const QString &payloadPath, QJsonObject metadata, const QString &destination,
           QString *error = nullptr);
// Rehashes the payload and compares it with the metadata.
bool verify(const QString &path, QString *error = nullptr);
// Replaces the metadata (for example after an edit) without touching the payload.
bool updateMetadata(const QString &path, const QJsonObject &metadata, QString *error = nullptr);
// Copies the payload out as a plain .mkv file (no re-encoding).
bool extractPayload(const QString &path, const QString &destination, QString *error = nullptr);
// FFmpeg/FFprobe input arguments for any clip: "-i path" for ordinary videos, and the Matroska demuxer
// started at the payload offset for a .cfclip. Empty when the archive cannot be read.
QStringList inputArguments(const QString &path, QString *error = nullptr);

// Read-only view of the payload, for QMediaPlayer::setSourceDevice(): the player sees a plain .mkv file.
class PayloadDevice : public QIODevice {
    Q_OBJECT
  public:
    explicit PayloadDevice(QString path, QObject *parent = nullptr);
    bool open(OpenMode mode) override;
    void close() override;
    bool isSequential() const override {
        return false;
    }
    qint64 size() const override {
        return info_.payloadSize;
    }
    bool seek(qint64 position) override;
    QString errorText() const {
        return error_;
    }

  protected:
    qint64 readData(char *data, qint64 maxSize) override;
    qint64 writeData(const char *, qint64) override {
        return -1;
    }

  private:
    QString path_, error_;
    Info info_;
    QIODevice *file_ = nullptr;
};
} // namespace cf::archive
