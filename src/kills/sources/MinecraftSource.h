#pragma once
#include "kills/KillSource.h"
#include <QFile>
#include <QTimer>
namespace cf {
// Follows the log of the Minecraft that is running, whatever the launcher.
class MinecraftSource : public KillSource {
    Q_OBJECT
  public:
    explicit MinecraftSource(QObject *parent, QStringList logs = {});
    void start() override;
    void stop() override;
    // Every known latest.log of this PC.
    static QStringList logFiles();

  private:
    void poll();
    void follow(const QString &path);
    QStringList logs_; // fixed list, for the tests
    QTimer timer_;
    QFile file_;
    QByteArray rest_;
    QString user_;
    int ticks_ = 0;
};
} // namespace cf
