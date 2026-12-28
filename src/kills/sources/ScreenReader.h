#pragma once
#include "TextReader.h"
#include <QObject>
#include <memory>
namespace cf {
// The slow half of ScreenSource, on its own thread.
class ScreenReader : public QObject {
    Q_OBJECT
  public:
    void reset(const QStringList &names);
    // The banner, when there is one, is the last picture.
    void read(const QList<QImage> &images, bool banner, qint64 at);
  signals:
    void killed(qint64 at);
    void done();

  private:
    std::unique_ptr<TextReader> text_; // made on the worker thread, at the first picture
    KillFeed feed_;
    QList<QImage> last_;
    QList<QList<TextWord>> words_;
};
} // namespace cf
