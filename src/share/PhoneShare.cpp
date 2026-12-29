#include "PhoneShare.h"
#include "LanAddress.h"
#include "PhonePage.h"
#include "QrCode.h"
#include <QBuffer>
#include <QFile>
#include <QFileInfo>
#include <QRandomGenerator>
#include <QTcpSocket>
#include <QUrl>
#include <algorithm>
#include <memory>
namespace cf {
namespace {
constexpr qint64 kChunk = 256 * 1024;
constexpr int kLongestRequest = 16 * 1024, kMostPhones = 8;
QByteArray head(const QByteArray &status, const QByteArray &type, qint64 length, const QByteArray &more = {}) {
    return "HTTP/1.1 " + status + "\r\nContent-Type: " + type + "\r\nContent-Length: " + QByteArray::number(length) +
           "\r\nConnection: close\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nReferrer-Policy: no-referrer\r\n" + more + "\r\n";
}
void refuse(QTcpSocket *phone, const QByteArray &status, const QByteArray &more = {}) {
    phone->write(head(status, "text/plain", 0, more));
    phone->disconnectFromHost();
}
} // namespace

PhoneShare::PhoneShare(QObject *parent) : QObject(parent) {
    server_.setMaxPendingConnections(kMostPhones);
    connect(&server_, &QTcpServer::newConnection, this, &PhoneShare::connected);
    idle_.setSingleShot(true);
    idle_.setInterval(kIdleMs);
    connect(&idle_, &QTimer::timeout, this, &PhoneShare::stop);
}
bool PhoneShare::fail(const QString &why) {
    error_ = why;
    emit changed();
    return false;
}
bool PhoneShare::start(const QString &file, const QString &name, QHostAddress address) {
    stop();
    error_.clear();
    name_ = name;
    if (QFileInfo(file).size() <= 0)
        return fail("Fichier introuvable.");
    if (address.isNull())
        address = lanAddress();
    if (address.isNull())
        return fail("Ce PC n'est relié à aucun réseau local. Branche-le à ta box, en Wi-Fi ou par câble.");
    if (!server_.listen(address))
        return fail("Impossible d'ouvrir le partage : " + server_.errorString());
    quint32 words[4];
    QRandomGenerator::system()->fillRange(words);
    secret_ = QString::fromLatin1(QByteArray(reinterpret_cast<const char *>(words), sizeof words)
                                      .toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals));
    file_ = file;
    url_ = QString("http://%1:%2/%3").arg(address.toString()).arg(server_.serverPort()).arg(secret_);
    QByteArray png;
    QBuffer buffer(&png);
    QrCode::encode(url_.toLatin1()).image(8).save(&buffer, "PNG");
    code_ = "data:image/png;base64," + QString::fromLatin1(png.toBase64());
    idle_.start();
    emit changed();
    return true;
}
void PhoneShare::stop() {
    if (!server_.isListening() && url_.isEmpty())
        return;
    server_.close();
    idle_.stop();
    const auto phones = std::exchange(phones_, {});
    for (auto *phone : phones)
        phone->abort();
    file_.clear();
    url_.clear();
    code_.clear();
    secret_.clear();
    opened_ = false;
    progress_ = 0;
    emit changed();
}
void PhoneShare::connected() {
    while (auto *phone = server_.nextPendingConnection()) {
        if (phones_.size() >= kMostPhones) {
            phone->abort();
            phone->deleteLater();
            continue;
        }
        phones_.insert(phone);
        connect(phone, &QTcpSocket::disconnected, this, [this, phone] {
            phones_.remove(phone);
            phone->deleteLater();
        });
        QTimer::singleShot(15000, phone, [phone] { // a connection that never asks for anything
            if (!phone->property("answered").toBool())
                phone->abort();
        });
        connect(phone, &QTcpSocket::readyRead, this, [this, phone] {
            if (phone->property("answered").toBool()) {
                phone->readAll();
                return;
            }
            const QByteArray request = phone->peek(kLongestRequest);
            if (request.contains("\r\n\r\n")) {
                phone->setProperty("answered", true);
                phone->readAll();
                answer(phone, request);
            } else if (request.size() >= kLongestRequest) {
                phone->abort();
            }
        });
    }
}
void PhoneShare::answer(QTcpSocket *phone, const QByteArray &request) {
    const auto lines = request.left(request.indexOf("\r\n\r\n")).split('\n');
    const auto first = lines.first().trimmed().split(' ');
    const bool headOnly = first.first() == "HEAD";
    if (first.size() != 3 || (first.first() != "GET" && !headOnly))
        return refuse(phone, "405 Method Not Allowed", "Allow: GET, HEAD\r\n");
    const QByteArray target = first[1], page = "/" + secret_.toLatin1(), video = page + "/video.mp4";
    const QByteArray path = target.left(target.indexOf('?') < 0 ? target.size() : target.indexOf('?'));
    if (path != page && path != video)
        return refuse(phone, "404 Not Found");
    idle_.start();
    if (path == page) {
        const QByteArray body = phonePage(name_, QString::fromLatin1(video), QFileInfo(file_).size());
        phone->write(head("200 OK", "text/html; charset=utf-8", body.size(), "Content-Security-Policy: default-src 'none'; media-src 'self'; style-src 'unsafe-inline'\r\n"));
        if (!headOnly)
            phone->write(body);
        phone->disconnectFromHost();
        if (!opened_) {
            opened_ = true;
            emit changed();
        }
        return;
    }
    QByteArray range;
    for (const auto &line : lines)
        if (line.toLower().startsWith("range:"))
            range = line.mid(6).trimmed();
    sendVideo(phone, range, headOnly, target.endsWith("?download"));
}
void PhoneShare::sendVideo(QTcpSocket *phone, const QByteArray &range, bool headOnly, bool download) {
    auto file = std::make_shared<QFile>(file_);
    if (!file->open(QIODevice::ReadOnly))
        return refuse(phone, "404 Not Found");
    const qint64 size = file->size();
    qint64 from = 0, to = size - 1;
    const bool partial = range.startsWith("bytes=") && !range.contains(',');
    if (partial) { // "first-last", "first-" or "-length": iPhones ask for videos piece by piece
        const auto ends = range.mid(6).split('-');
        if (ends.size() == 2) {
            if (ends[0].isEmpty())
                from = std::max<qint64>(0, size - ends[1].toLongLong());
            else {
                from = ends[0].toLongLong();
                if (!ends[1].isEmpty())
                    to = std::min(to, ends[1].toLongLong());
            }
        }
        if (from < 0 || from > to)
            return refuse(phone, "416 Range Not Satisfiable", "Content-Range: bytes */" + QByteArray::number(size) + "\r\n");
    }
    QByteArray more = "Accept-Ranges: bytes\r\n";
    if (partial)
        more += "Content-Range: bytes " + QByteArray::number(from) + "-" + QByteArray::number(to) + "/" + QByteArray::number(size) + "\r\n";
    if (download)
        more += "Content-Disposition: attachment; filename*=UTF-8''" + QUrl::toPercentEncoding(name_ + ".mp4") + "\r\n";
    phone->write(head(partial ? "206 Partial Content" : "200 OK", "video/mp4", to - from + 1, more));
    if (headOnly || !file->seek(from)) {
        phone->disconnectFromHost();
        return;
    }
    // One piece at a time, whatever the size of the video: the next one waits until the phone has taken this one.
    auto left = std::make_shared<qint64>(to - from + 1);
    auto next = [this, phone, file, left, size, download] {
        if (phone->bytesToWrite() > kChunk)
            return;
        idle_.start();
        if (*left <= 0) {
            if (phone->bytesToWrite() == 0) {
                if (download && progress_ < 1) {
                    progress_ = 1;
                    emit changed();
                }
                phone->disconnectFromHost();
            }
            return;
        }
        const QByteArray piece = file->read(std::min(kChunk, *left));
        if (piece.isEmpty()) {
            phone->abort();
            return;
        }
        *left -= piece.size();
        phone->write(piece);
        if (download) {
            const double sent = std::min(0.99, double(size - *left) / double(size));
            if (sent - progress_ > 0.01) {
                progress_ = sent;
                emit changed();
            }
        }
    };
    connect(phone, &QTcpSocket::bytesWritten, this, next);
    next();
}
} // namespace cf
