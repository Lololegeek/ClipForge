#pragma once
#include <QByteArray>
#include <QElapsedTimer>
#include <QJsonObject>
#include <QString>
namespace cf {
// Rich presence through the Discord client running on this PC. Non-blocking: call show() on a timer,
// it connects, waits for Discord's READY and only sends when the game changes. Nothing happens without Discord.
class DiscordPresence {
  public:
    explicit DiscordPresence(QString applicationId);
    ~DiscordPresence();
    DiscordPresence(const DiscordPresence &) = delete;
    DiscordPresence &operator=(const DiscordPresence &) = delete;
    bool configured() const {
        return !appId_.isEmpty();
    }
    // game empty = ClipForge open without a game.
    void show(const QString &game);
    // Removes the presence and closes the connection.
    void clear();

  private:
    enum class State { Closed, Handshake, Ready };
    bool open();
    void close();
    bool write(quint32 op, const QJsonObject &body);
    bool readAvailable(); // false when Discord closed the pipe or refused the application id
    QString appId_;
    void *pipe_ = nullptr;
    State state_ = State::Closed;
    QByteArray buffer_;
    QElapsedTimer retry_;
    QString game_;      // game currently shown
    bool shown_ = false; // an activity was sent on this connection
    qint64 since_ = 0;  // start of the current game (Unix s), kept across reconnections
    quint64 nonce_ = 0;
};
} // namespace cf
