#include "CrosshairPainter.h"
#include "CrosshairShapes.h"
#include <QPainter>
#include <algorithm>
#include <cmath>
namespace cf {
namespace {
QTransform placed(const CrosshairLayer &l, QPointF centre) {
    QTransform t;
    t.translate(l.x + centre.x(), l.y + centre.y());
    t.rotate(l.rotation);
    t.translate(-centre.x(), -centre.y());
    return t;
}
struct Ready {
    const CrosshairLayer *layer;
    CrosshairShape shape;
    QImage picture;
    QRectF box; // where it is drawn, before the rotation and the offset
};
Ready prepare(const CrosshairLayer &l) {
    Ready r{&l, crosshairShape(l), {}, {}};
    if (l.shape == CrosshairLayer::Image) {
        r.picture = QImage::fromData(l.image, "PNG");
        if (!r.picture.isNull()) {
            const int height =
                std::max(1, int(std::lround(double(r.picture.height()) * l.size / r.picture.width())));
            r.box = QRectF(-(l.size / 2), -(height / 2), l.size, height);
            r.shape.centre = r.box.center();
        }
    } else if (!r.shape.path.isEmpty()) {
        r.box = r.shape.path.boundingRect().adjusted(-l.outline, -l.outline, l.outline, l.outline);
    }
    return r;
}
void draw(QPainter &p, const Ready &r) {
    const auto &l = *r.layer;
    p.setTransform(placed(l, r.shape.centre), true);
    if (!r.picture.isNull()) {
        // Twice or three times as big, the pixels stay square; any other size is smoothed.
        p.setRenderHint(QPainter::SmoothPixmapTransform, l.size % r.picture.width() || l.rotation % 90);
        p.drawImage(r.box, r.picture);
        return;
    }
    p.setRenderHint(QPainter::Antialiasing, r.shape.smooth);
    if (l.outline) {
        // The outline goes all around: it is a line twice as wide, half hidden by the shape drawn over it.
        QPainterPathStroker pen;
        pen.setWidth(2 * l.outline);
        pen.setJoinStyle(Qt::MiterJoin);
        QPainterPath around = pen.createStroke(r.shape.path);
        around.setFillRule(Qt::WindingFill);
        p.fillPath(around, l.outlineColor);
    }
    p.fillPath(r.shape.path, l.color);
}
} // namespace
QImage paintCrosshair(const CrosshairDesign &design) {
    QVector<Ready> layers;
    double reach = 0;
    for (const auto &l : design.layers) {
        auto r = prepare(l);
        if (r.box.isEmpty())
            continue;
        const auto box = placed(l, r.shape.centre).mapRect(r.box);
        reach = std::max({reach, -box.left(), -box.top(), box.right(), box.bottom()});
        layers << r;
    }
    if (layers.isEmpty())
        return {};
    const int half = int(std::ceil(reach)) + 1; // one more pixel for the soft edges
    QImage out(2 * half, 2 * half, QImage::Format_ARGB32_Premultiplied);
    out.fill(Qt::transparent);
    QPainter p(&out);
    for (const auto &r : layers) {
        // On its own picture first: a half transparent shape must not let its own outline show through.
        QImage sheet(out.size(), out.format());
        sheet.fill(Qt::transparent);
        QPainter q(&sheet);
        q.translate(half, half);
        draw(q, r);
        q.end();
        p.setOpacity(r.layer->opacity);
        p.drawImage(0, 0, sheet);
    }
    return out;
}
} // namespace cf
