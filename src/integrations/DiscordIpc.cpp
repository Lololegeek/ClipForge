#include "DiscordIpc.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QtEndian>
namespace cf::discord {
QByteArray encode(quint32 op, const QJsonObject &body) {
    const QByteArray json = QJsonDocument(body).toJson(QJsonDocument::Compact);
    QByteArray frame(8, Qt::Uninitialized);
    qToLittleEndian<quint32>(op, frame.data());
    qToLittleEndian<quint32>(quint32(json.size()), frame.data() + 4);
    return frame + json;
}
QList<Message> decode(QByteArray &buffer) {
    QList<Message> out;
    while (buffer.size() >= 8) {
        const quint32 op = qFromLittleEndian<quint32>(buffer.constData());
        const quint32 length = qFromLittleEndian<quint32>(buffer.constData() + 4);
        if (quint64(buffer.size()) < 8ull + length)
            break;
        out << Message{op, QJsonDocument::fromJson(buffer.mid(8, int(length))).object()};
        buffer.remove(0, int(8 + length));
    }
    return out;
}
QString details(const QString &game) {
    // Discord refuses fields over 128 characters: shorten a very long title instead of losing the presence.
    QString name = game.simplified();
    if (name.size() > 96)
        name = name.left(95) + QChar(0x2026);
    return name.isEmpty() ? QStringLiteral("Clippe avec ClipForge") : "Clippe " + name + " avec ClipForge";
}
QJsonObject activity(const QString &game, qint64 startSeconds) {
    return {{"type", 0},
            {"details", details(game)},
            {"timestamps", QJsonObject{{"start", startSeconds}}},
            {"assets", QJsonObject{{"large_image", kLogoUrl}, {"large_text", "ClipForge"}}},
            {"buttons", QJsonArray{QJsonObject{{"label", "Télécharger ClipForge"}, {"url", kDownloadUrl}}}}};
}
QJsonObject setActivity(qint64 pid, const QJsonObject &activity, const QString &nonce) {
    QJsonObject args{{"pid", pid}};
    if (!activity.isEmpty())
        args["activity"] = activity;
    return {{"cmd", "SET_ACTIVITY"}, {"args", args}, {"nonce", nonce}};
}
} // namespace cf::discord
