#pragma once
#include "LocalApi.h"
#include "kills/KillSource.h"
#include <QSet>
#include <QTimer>
namespace cf {
class LeagueSource : public KillSource {
    Q_OBJECT
  public:
    explicit LeagueSource(QObject *parent, QString root = "https://127.0.0.1:2999");
    void start() override;
    void stop() override;

  private:
    void poll();
    void findPlayer();
    void read(const QJsonDocument &events);
    LocalApi api_;
    QTimer timer_;
    QSet<QString> me_; // how the events may call the player
    qint64 lastEvent_ = -1;
    bool active_ = false, primed_ = false, waiting_ = false;
};
} // namespace cf
