#include "archive/ClipArchive.h"
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>
#include <QUuid>
#include <QtEndian>
#include <array>
#include <cstring>
namespace cf::archive {
namespace {
constexpr qint64 kChunk = 1 << 20;
constexpr char kKind[4] = {'M', 'K', 'V', ' '};

void fail(QString *error, const QString &message) {
    if (error)
        *error = message;
}

QByteArray header(const Info &i) {
    QByteArray h(kHeaderSize, '\0');
    auto *p = reinterpret_cast<uchar *>(h.data());
    memcpy(p, kMagic, 8);
    qToLittleEndian<quint16>(kVersion, p + 8);
    qToLittleEndian<quint16>(kHeaderSize, p + 10);
    qToLittleEndian<quint32>(i.flags, p + 12);
    qToLittleEndian<quint64>(quint64(i.payloadOffset), p + 16);
    qToLittleEndian<quint64>(quint64(i.payloadSize), p + 24);
    qToLittleEndian<quint64>(quint64(i.metadataOffset), p + 32);
    qToLittleEndian<quint32>(quint32(i.metadataSize), p + 40);
    memcpy(p + 44, kKind, 4);
    qToLittleEndian<quint32>(crc32(h.left(60)), p + 60);
    return h;
}

bool hashRange(QFile &f, qint64 offset, qint64 size, QByteArray *digest) {
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!f.seek(offset))
        return false;
    for (qint64 left = size; left > 0;) {
        const QByteArray block = f.read(std::min(left, kChunk));
        if (block.isEmpty())
            return false;
        hash.addData(block);
        left -= block.size();
    }
    *digest = hash.result().toHex();
    return true;
}
} // namespace

quint32 crc32(const QByteArray &data) {
    static const auto table = [] {
        std::array<quint32, 256> t{};
        for (quint32 n = 0; n < 256; ++n) {
            quint32 c = n;
            for (int k = 0; k < 8; ++k)
                c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            t[n] = c;
        }
        return t;
    }();
    quint32 c = 0xFFFFFFFFu;
    for (const char b : data)
        c = table[(c ^ quint8(b)) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

bool isArchivePath(const QString &path) {
    return QFileInfo(path).suffix().compare(kSuffix, Qt::CaseInsensitive) == 0;
}

QString archivePathFor(const QString &source) {
    const QFileInfo f(source);
    return f.absoluteDir().filePath(f.completeBaseName() + "." + kSuffix);
}

std::optional<Info> read(const QString &path, QString *error) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        fail(error, "Clip illisible : " + f.errorString());
        return std::nullopt;
    }
    const QByteArray h = f.read(kHeaderSize);
    if (h.size() != kHeaderSize || memcmp(h.constData(), kMagic, 8) != 0) {
        fail(error, "Ce fichier n'est pas un clip ClipForge (.cfclip).");
        return std::nullopt;
    }
    const auto *p = reinterpret_cast<const uchar *>(h.constData());
    if (qFromLittleEndian<quint32>(p + 60) != crc32(h.left(60))) {
        fail(error, "En-tête du clip endommagé.");
        return std::nullopt;
    }
    Info i;
    i.version = qFromLittleEndian<quint16>(p + 8);
    if (i.version != kVersion || qFromLittleEndian<quint16>(p + 10) != kHeaderSize ||
        memcmp(p + 44, kKind, 4) != 0) {
        fail(error, "Version de clip non prise en charge : mettez ClipForge à jour.");
        return std::nullopt;
    }
    i.flags = qFromLittleEndian<quint32>(p + 12);
    i.payloadOffset = qint64(qFromLittleEndian<quint64>(p + 16));
    i.payloadSize = qint64(qFromLittleEndian<quint64>(p + 24));
    i.metadataOffset = qint64(qFromLittleEndian<quint64>(p + 32));
    i.metadataSize = qFromLittleEndian<quint32>(p + 40);
    const qint64 total = f.size();
    // Unsigned values above INT64_MAX come out negative here, so the sign checks also reject them.
    const bool ranges = i.payloadOffset >= kHeaderSize && i.payloadSize > 0 &&
                        i.payloadSize <= total - i.payloadOffset && i.metadataOffset >= kHeaderSize &&
                        i.metadataSize <= kMaxMetadata && i.metadataSize <= total - i.metadataOffset &&
                        (i.metadataOffset >= i.payloadOffset + i.payloadSize ||
                         i.metadataOffset + i.metadataSize <= i.payloadOffset);
    if (!ranges) {
        fail(error, "Clip tronqué ou endommagé.");
        return std::nullopt;
    }
    if (i.metadataSize > 0) {
        if (!f.seek(i.metadataOffset)) {
            fail(error, "Clip tronqué ou endommagé.");
            return std::nullopt;
        }
        QJsonParseError parse{};
        const auto doc = QJsonDocument::fromJson(f.read(i.metadataSize), &parse);
        if (parse.error != QJsonParseError::NoError || !doc.isObject()) {
            fail(error, "Informations du clip illisibles.");
            return std::nullopt;
        }
        i.metadata = doc.object();
    }
    return i;
}

bool write(const QString &payloadPath, QJsonObject metadata, const QString &destination, QString *error) {
    QFile in(payloadPath);
    if (!in.open(QIODevice::ReadOnly)) {
        fail(error, "Vidéo source illisible : " + in.errorString());
        return false;
    }
    // EBML magic: only Matroska payloads are accepted, which is what the readers expect.
    if (in.peek(4) != QByteArray::fromHex("1a45dfa3")) {
        fail(error, "La vidéo à ranger doit être au format Matroska.");
        return false;
    }
    if (QFileInfo::exists(destination)) {
        fail(error, "Choisissez un nouveau fichier : un clip existe déjà à cet emplacement.");
        return false;
    }
    // QSaveFile writes beside the destination and renames only on commit(): no half-written .cfclip.
    QSaveFile out(destination);
    if (!out.open(QIODevice::WriteOnly)) {
        fail(error, "Écriture impossible : " + out.errorString());
        return false;
    }
    Info i;
    i.flags = kFlagPayloadHash;
    i.payloadOffset = kHeaderSize;
    out.write(QByteArray(kHeaderSize, '\0'));
    QCryptographicHash hash(QCryptographicHash::Sha256);
    while (!in.atEnd()) {
        const QByteArray block = in.read(kChunk);
        if (block.isEmpty() || out.write(block) != block.size()) {
            fail(error, "Écriture du clip interrompue (disque plein ?).");
            out.cancelWriting();
            return false;
        }
        hash.addData(block);
        i.payloadSize += block.size();
    }
    metadata["format"] = "cfclip";
    metadata["formatVersion"] = kVersion;
    metadata["payload"] = QJsonObject{{"container", "matroska"},
                                      {"size", i.payloadSize},
                                      {"sha256", QString::fromLatin1(hash.result().toHex())}};
    if (!metadata.contains("packed"))
        metadata["packed"] = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    const QByteArray json = QJsonDocument(metadata).toJson(QJsonDocument::Compact);
    if (json.size() > kMaxMetadata) {
        fail(error, "Informations du clip trop volumineuses.");
        out.cancelWriting();
        return false;
    }
    i.metadataOffset = i.payloadOffset + i.payloadSize;
    i.metadataSize = json.size();
    if (out.write(json) != json.size() || !out.seek(0) || out.write(header(i)) != kHeaderSize) {
        fail(error, "Écriture du clip interrompue (disque plein ?).");
        out.cancelWriting();
        return false;
    }
    if (QFileInfo::exists(destination) || !out.commit()) {
        fail(error, "Enregistrement du clip impossible.");
        return false;
    }
    return true;
}

bool verify(const QString &path, QString *error) {
    const auto i = read(path, error);
    if (!i)
        return false;
    const QString expected = i->metadata["payload"].toObject()["sha256"].toString();
    if (!(i->flags & kFlagPayloadHash) || expected.isEmpty()) {
        fail(error, "Ce clip n'a pas d'empreinte à vérifier.");
        return false;
    }
    QFile f(path);
    QByteArray digest;
    if (!f.open(QIODevice::ReadOnly) || !hashRange(f, i->payloadOffset, i->payloadSize, &digest)) {
        fail(error, "Lecture du clip impossible.");
        return false;
    }
    if (QString::fromLatin1(digest) != expected) {
        fail(error, "La vidéo du clip est endommagée (empreinte différente).");
        return false;
    }
    return true;
}

bool updateMetadata(const QString &path, const QJsonObject &metadata, QString *error) {
    const auto i = read(path, error);
    if (!i)
        return false;
    QJsonObject next = metadata;
    // The payload description belongs to the payload: callers cannot change it.
    for (const auto key : {"format", "formatVersion", "payload"})
        next[key] = i->metadata.value(key);
    const QByteArray json = QJsonDocument(next).toJson(QJsonDocument::Compact);
    if (json.size() > kMaxMetadata) {
        fail(error, "Informations du clip trop volumineuses.");
        return false;
    }
    QFile f(path);
    if (!f.open(QIODevice::ReadWrite)) {
        fail(error, "Clip en lecture seule : " + f.errorString());
        return false;
    }
    // The new metadata is appended and only then referenced by the header: a crash in between leaves the
    // old, complete metadata in use. The old block stays behind as a few unused kilobytes.
    Info n = *i;
    n.metadataOffset = f.size();
    n.metadataSize = json.size();
    if (!f.seek(n.metadataOffset) || f.write(json) != json.size() || !f.flush()) {
        fail(error, "Écriture des informations impossible.");
        return false;
    }
    if (!f.seek(0) || f.write(header(n)) != kHeaderSize || !f.flush()) {
        fail(error, "Écriture de l'en-tête impossible.");
        return false;
    }
    return true;
}

bool extractPayload(const QString &path, const QString &destination, QString *error) {
    const auto i = read(path, error);
    if (!i)
        return false;
    if (QFileInfo::exists(destination)) {
        fail(error, "Choisissez un nouveau fichier de sortie.");
        return false;
    }
    QFile in(path);
    QSaveFile out(destination);
    if (!in.open(QIODevice::ReadOnly) || !in.seek(i->payloadOffset) || !out.open(QIODevice::WriteOnly)) {
        fail(error, "Extraction impossible.");
        return false;
    }
    for (qint64 left = i->payloadSize; left > 0;) {
        const QByteArray block = in.read(std::min(left, kChunk));
        if (block.isEmpty() || out.write(block) != block.size()) {
            fail(error, "Extraction interrompue.");
            out.cancelWriting();
            return false;
        }
        left -= block.size();
    }
    if (!out.commit()) {
        fail(error, "Extraction impossible.");
        return false;
    }
    return true;
}

QStringList inputArguments(const QString &path, QString *error) {
    if (!isArchivePath(path))
        return {"-i", path};
    const auto i = read(path, error);
    if (!i)
        return {};
    // The demuxer is named explicitly: format probing looks at byte 0, which is our header.
    return {"-f", "matroska", "-skip_initial_bytes", QString::number(i->payloadOffset), "-i", path};
}

PayloadDevice::PayloadDevice(QString path, QObject *parent) : QIODevice(parent), path_(std::move(path)) {}

bool PayloadDevice::open(OpenMode mode) {
    if ((mode & WriteOnly) || isOpen())
        return false;
    const auto i = archive::read(path_, &error_);
    if (!i)
        return false;
    auto *f = new QFile(path_, this);
    if (!f->open(QIODevice::ReadOnly) || !f->seek(i->payloadOffset)) {
        error_ = f->errorString();
        delete f;
        return false;
    }
    info_ = *i;
    file_ = f;
    return QIODevice::open(ReadOnly | (mode & Unbuffered));
}

void PayloadDevice::close() {
    QIODevice::close();
    delete file_;
    file_ = nullptr;
}

bool PayloadDevice::seek(qint64 position) {
    if (!file_ || position < 0 || position > info_.payloadSize)
        return false;
    return QIODevice::seek(position) && file_->seek(info_.payloadOffset + position);
}

qint64 PayloadDevice::readData(char *data, qint64 maxSize) {
    if (!file_)
        return -1;
    const qint64 left = info_.payloadSize - (file_->pos() - info_.payloadOffset);
    if (left <= 0)
        return 0; // end of the payload: the metadata after it is not part of the video
    return file_->read(data, std::min(maxSize, left));
}
} // namespace cf::archive
