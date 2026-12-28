#pragma once
#include <QImage>
#include <QList>
#include <QRectF>
#include <QSize>
#include <functional>
#include <mutex>
struct gs_texture;
struct gs_stage_surface;
namespace cf {
// Copies small regions of the picture OBS is composing. Only the regions leave the graphics card, and only when
// asked, so the cost is close to nothing.
class FrameGrabber {
  public:
    using Done = std::function<void(QList<QImage>, qint64)>; // called on OBS's graphics thread
    explicit FrameGrabber(Done done) : done_(std::move(done)) {}
    ~FrameGrabber();
    // regions: fractions of the captured source, which is centred in the picture. One request at a time.
    void request(const QList<QRectF> &regions, QSize source);
    // Before obs_shutdown().
    void release();

  private:
    enum class Step { Idle, Wanted, Copied };
    struct Copy {
        gs_texture *texture = nullptr;
        gs_stage_surface *stage = nullptr;
        QSize size;
    };
    static void rendered(void *self);
    void copy();
    void collect();
    void freeCopies();
    Done done_;
    std::mutex mutex_;
    QList<QRectF> regions_;
    QSize source_;
    QList<Copy> copies_;
    Step step_ = Step::Idle;
    int wait_ = 0;
    qint64 at_ = 0;
    bool attached_ = false;
};
} // namespace cf
