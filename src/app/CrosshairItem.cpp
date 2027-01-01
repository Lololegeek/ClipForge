#include "CrosshairItem.h"
#include "crosshair/design/CrosshairPainter.h"
#include <QPainter>
#include <algorithm>
#include <cmath>
namespace cf {
CrosshairItem::CrosshairItem(QQuickItem *parent) : QQuickPaintedItem(parent) {}
void CrosshairItem::setDesign(const QVariantMap &values) {
    if (values == values_)
        return;
    values_ = values;
    picture_ = paintCrosshair(CrosshairDesign::fromJson(QJsonObject::fromVariantMap(values)));
    update();
    emit changed();
}
void CrosshairItem::setZoom(double zoom) {
    if (zoom == zoom_)
        return;
    zoom_ = zoom;
    update();
    emit changed();
}
void CrosshairItem::paint(QPainter *p) {
    if (picture_.isNull())
        return;
    double scale = zoom_;
    if (scale <= 0) {
        const double fit = std::min(width() / picture_.width(), height() / picture_.height());
        scale = fit >= 1 ? std::min(2.0, std::floor(fit)) : fit;
    }
    // Squares stay squares when it is bigger than in the game; smaller, they are averaged.
    p->setRenderHint(QPainter::SmoothPixmapTransform, scale < 1);
    const double w = picture_.width() * scale, h = picture_.height() * scale;
    p->drawImage(QRectF(std::round((width() - w) / 2), std::round((height() - h) / 2), w, h), picture_);
}
} // namespace cf
