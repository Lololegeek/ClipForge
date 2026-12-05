#pragma once
#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QString>
// Discord local RPC protocol (named pipe \\.\pipe\discord-ipc-N): frames and payloads, no I/O here.
namespace cf::discord {
enum Opcode : quint32 { Handshake = 0, Frame = 1, Close = 2, Ping = 3, Pong = 4 };
struct Message {
    quint32 op = 0;
    QJsonObject body;
};
inline constexpr auto kDownloadUrl = "https://lololegeek.github.io/ClipForge/telechargement/";
inline constexpr auto kLogoUrl = "https://raw.githubusercontent.com/Lololegeek/ClipForge/main/assets/branding/clipforge-logo-carre.png";
// 8-byte header (opcode, length; little-endian) followed by the UTF-8 JSON body.
QByteArray encode(quint32 op, const QJsonObject &body);
// Takes every complete frame from the front of buffer; an incomplete tail stays for the next read.
QList<Message> decode(QByteArray &buffer);
// "Clippe <game> avec ClipForge", or "Clippe avec ClipForge" without a game.
QString details(const QString &game);
// Activity shown on the profile: details, elapsed time since startSeconds (Unix time), logo and download button.
QJsonObject activity(const QString &game, qint64 startSeconds);
// SET_ACTIVITY command; an empty activity removes the presence.
QJsonObject setActivity(qint64 pid, const QJsonObject &activity, const QString &nonce);
} // namespace cf::discord
