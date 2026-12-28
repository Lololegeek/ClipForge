#include "FrameGrabber.h"
#include <QDateTime>
#include <algorithm>
#include <cstring>
#include <obs.h>
namespace cf {
namespace {
constexpr int kReadAfter = 2; // frames before reading the copy back, so the graphics card is never waited for
}
FrameGrabber::~FrameGrabber() {
    release();
}
void FrameGrabber::request(const QList<QRectF> &regions, QSize source) {
    {
        std::scoped_lock lock(mutex_);
        if (step_ != Step::Idle)
            return;
        regions_ = regions;
        source_ = source;
        step_ = Step::Wanted;
    }
    if (!attached_) {
        attached_ = true;
        obs_add_main_rendered_callback(&FrameGrabber::rendered, this);
    }
}
void FrameGrabber::release() {
    if (!attached_)
        return;
    attached_ = false;
    obs_remove_main_rendered_callback(&FrameGrabber::rendered, this);
    obs_enter_graphics();
    freeCopies();
    obs_leave_graphics();
    step_ = Step::Idle;
}
void FrameGrabber::freeCopies() {
    for (auto &c : copies_) {
        gs_texture_destroy(c.texture);
        gs_stagesurface_destroy(c.stage);
    }
    copies_.clear();
}
void FrameGrabber::rendered(void *self) {
    auto *grabber = static_cast<FrameGrabber *>(self);
    std::unique_lock lock(grabber->mutex_);
    if (grabber->step_ == Step::Wanted)
        grabber->copy();
    else if (grabber->step_ == Step::Copied && --grabber->wait_ <= 0)
        grabber->collect();
}
void FrameGrabber::copy() {
    auto *picture = obs_get_main_texture();
    if (!picture)
        return;
    const QSize canvas(int(gs_texture_get_width(picture)), int(gs_texture_get_height(picture)));
    const auto format = gs_texture_get_color_format(picture);
    if (format != GS_RGBA && format != GS_BGRA && format != GS_BGRX) { // HDR canvas: ClipForge never asks for one
        step_ = Step::Idle;
        return;
    }
    const QSize shown = source_.isEmpty() ? canvas : source_.scaled(canvas, Qt::KeepAspectRatio);
    const QPoint corner((canvas.width() - shown.width()) / 2, (canvas.height() - shown.height()) / 2);
    QList<QRect> rects;
    for (const auto &r : regions_)
        rects << QRect(corner.x() + int(r.x() * shown.width()), corner.y() + int(r.y() * shown.height()), int(r.width() * shown.width()),
                       int(r.height() * shown.height()))
                     .intersected(QRect(QPoint(0, 0), canvas));
    const bool same = rects.size() == copies_.size() &&
                      std::equal(rects.cbegin(), rects.cend(), copies_.cbegin(), [](const QRect &r, const Copy &c) { return r.size() == c.size; });
    if (!same) {
        freeCopies();
        for (const auto &r : rects)
            copies_ << Copy{gs_texture_create(r.width(), r.height(), format, 1, nullptr, 0), gs_stagesurface_create(r.width(), r.height(), format),
                            r.size()};
    }
    for (qsizetype i = 0; i < rects.size(); ++i) {
        const auto &c = copies_[i];
        if (!c.texture || !c.stage) {
            freeCopies();
            step_ = Step::Idle;
            return;
        }
        gs_copy_texture_region(c.texture, 0, 0, picture, rects[i].x(), rects[i].y(), rects[i].width(), rects[i].height());
        gs_stage_texture(c.stage, c.texture);
    }
    at_ = QDateTime::currentMSecsSinceEpoch();
    wait_ = kReadAfter;
    step_ = Step::Copied;
}
void FrameGrabber::collect() {
    step_ = Step::Idle;
    QList<QImage> images;
    for (const auto &c : copies_) {
        uint8_t *data = nullptr;
        uint32_t stride = 0;
        if (!gs_stagesurface_map(c.stage, &data, &stride))
            return;
        const bool rgba = gs_stagesurface_get_color_format(c.stage) == GS_RGBA;
        QImage image(c.size, rgba ? QImage::Format_RGBX8888 : QImage::Format_RGB32);
        for (int y = 0; y < c.size.height(); ++y)
            std::memcpy(image.scanLine(y), data + size_t(stride) * y, size_t(c.size.width()) * 4);
        gs_stagesurface_unmap(c.stage);
        images << image;
    }
    done_(images, at_);
}
} // namespace cf
