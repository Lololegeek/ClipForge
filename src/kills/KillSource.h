#pragma once
#include <QObject>
#include <QStringList>
namespace cf {
// One way of learning about kills, running only while a game that needs it is open.
class KillSource : public QObject {
    Q_OBJECT
  public:
    using QObject::QObject;
    virtual void start() = 0;
    virtual void stop() = 0;
    void setNames(const QStringList &names) {
        names_ = names;
    }
  signals:
    void killed(qint64 at); // epoch ms

  protected:
    QStringList names_;
};
} // namespace cf
