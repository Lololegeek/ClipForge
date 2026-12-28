#pragma once
#include "kills/KillGames.h"
#include "kills/KillSource.h"
#include <QElapsedTimer>
#include <QImage>
#include <QThread>
#include <QTimer>
namespace cf {
class ScreenReader;
// Reads the kill feed in the picture being captured: asks for a few regions, then reads them on its own thread.
class ScreenSource : public KillSource {
    Q_OBJECT
  public:
    explicit ScreenSource(QObject *parent);
    ~ScreenSource() override;
    void setGame(const KillGame &game);
    // The game is on screen (or captured on its own): otherwise there is nothing to read.
    void setVisible(bool visible) {
        visible_ = visible;
    }
    void start() override;
    void stop() override;
    // Answer to wanted(): one picture per region, in the same order.
    void frames(const QList<QImage> &images, qint64 at);
  signals:
    void wanted(QList<QRectF> regions);

  private:
    void ask();
    KillGame game_;
    QThread thread_;
    ScreenReader *reader_;
    QTimer timer_;
    QElapsedTimer asked_;
    bool busy_ = false, visible_ = false;
};
} // namespace cf
