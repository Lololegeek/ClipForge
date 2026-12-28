#pragma once
#include "LocalApi.h"
#include "kills/KillSource.h"
#include <QTimer>
namespace cf {
class WarThunderSource : public KillSource {
    Q_OBJECT
  public:
    explicit WarThunderSource(QObject *parent, QString root = "http://127.0.0.1:8111");
    void start() override;
    void stop() override;

  private:
    void poll();
    LocalApi api_;
    QTimer timer_;
    qint64 last_ = 0;
    bool active_ = false, primed_ = false, waiting_ = false;
};
} // namespace cf
