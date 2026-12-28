#pragma once
#include "GameStateCounter.h"
#include "kills/KillSource.h"
#include <QTcpServer>
namespace cf {
// Receives the states posted by the game. Listens on this PC only, and refuses what does not carry the token.
class GameStateSource : public KillSource {
    Q_OBJECT
  public:
    GameStateSource(QObject *parent, QString token, quint16 port);
    void start() override;
    void stop() override;
    quint16 port() const {
        return server_.serverPort();
    }

  private:
    void accept();
    void received(const QByteArray &body);
    QString token_;
    quint16 port_;
    QTcpServer server_;
    GameStateCounter counter_;
};
} // namespace cf
