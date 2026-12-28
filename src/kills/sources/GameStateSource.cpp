#include "GameStateSource.h"
#include <QDateTime>
#include <QJsonDocument>
#include <QTcpSocket>
#include <memory>
namespace cf {
namespace {
constexpr qsizetype kLargest = 1 << 20;
qsizetype contentLength(const QByteArray &headers) {
    for (const auto &line : headers.split('\n'))
        if (const auto colon = line.indexOf(':'); colon > 0 && line.left(colon).trimmed().compare("content-length", Qt::CaseInsensitive) == 0)
            return line.mid(colon + 1).trimmed().toLongLong();
    return 0;
}
} // namespace

GameStateSource::GameStateSource(QObject *parent, QString token, quint16 port) : KillSource(parent), token_(std::move(token)), port_(port) {
    connect(&server_, &QTcpServer::newConnection, this, &GameStateSource::accept);
}
void GameStateSource::start() {
    if (!server_.isListening() && !server_.listen(QHostAddress::LocalHost, port_))
        qWarning().noquote() << "Game State Integration port unavailable:" << server_.errorString();
}
void GameStateSource::stop() {
    server_.close();
    counter_ = {};
}
void GameStateSource::accept() {
    while (auto *socket = server_.nextPendingConnection()) {
        connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        connect(socket, &QTcpSocket::readyRead, this, [this, socket, buffer = std::make_shared<QByteArray>()] {
            *buffer += socket->readAll();
            // The connection stays open between two states.
            for (;;) {
                const auto end = buffer->indexOf("\r\n\r\n");
                const auto length = end < 0 ? 0 : contentLength(buffer->left(end));
                if (buffer->size() > kLargest || length < 0 || length > kLargest) {
                    socket->abort();
                    return;
                }
                if (end < 0 || buffer->size() < end + 4 + length)
                    return;
                received(buffer->mid(end + 4, length));
                buffer->remove(0, end + 4 + length);
                socket->write("HTTP/1.1 200 OK\r\nContent-Length: 0\r\n\r\n");
            }
        });
    }
}
void GameStateSource::received(const QByteArray &body) {
    const auto state = QJsonDocument::fromJson(body).object();
    if (token_.isEmpty() || state["auth"].toObject()["token"].toString() != token_)
        return;
    for (int i = counter_.read(state); i > 0; --i)
        emit killed(QDateTime::currentMSecsSinceEpoch());
}
} // namespace cf
