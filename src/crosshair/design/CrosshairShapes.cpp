#include "CrosshairShapes.h"
#include <QPainterPathStroker>
#include <algorithm>
namespace cf {
namespace {
using Layer = CrosshairLayer;
// The four sides in the order of the angles of Qt (counterclockwise, from three o'clock).
struct Side {
    bool shown;
    int angle;
};
CrosshairShape cross(const Layer &l) {
    CrosshairShape s;
    const int half = l.thickness / 2, odd = l.thickness % 2; // odd: the middle is a pixel, not a corner
    s.centre = QPointF(odd, odd) / 2;
    s.path.setFillRule(Qt::WindingFill);
    if (l.up)
        s.path.addRect(-half, -l.gap - l.size, l.thickness, l.size);
    if (l.down)
        s.path.addRect(-half, odd + l.gap, l.thickness, l.size);
    if (l.left)
        s.path.addRect(-l.gap - l.size, -half, l.size, l.thickness);
    if (l.right)
        s.path.addRect(odd + l.gap, -half, l.size, l.thickness);
    return s;
}
CrosshairShape dot(const Layer &l) {
    CrosshairShape s;
    const QRectF box(-(l.size / 2), -(l.size / 2), l.size, l.size);
    s.centre = box.center();
    s.smooth = l.size > 3; // a smaller disc would only be a blur
    if (s.smooth)
        s.path.addEllipse(box);
    else
        s.path.addRect(box);
    return s;
}
CrosshairShape circle(const Layer &l) {
    CrosshairShape s;
    const QRectF box(-(l.size / 2), -(l.size / 2), l.size, l.size);
    s.centre = box.center();
    s.smooth = true;
    const double t = std::min<double>(l.thickness, l.size / 2.0);
    if (!l.gap && l.up && l.right && l.down && l.left) {
        s.path.addEllipse(box); // odd-even: the second ellipse is a hole
        if (t < l.size / 2.0)
            s.path.addEllipse(box.adjusted(t, t, -t, -t));
        return s;
    }
    const QRectF middle = box.adjusted(t / 2, t / 2, -t / 2, -t / 2);
    const double span = 90 - std::min(l.gap, 85);
    QPainterPathStroker pen;
    pen.setWidth(t);
    pen.setCapStyle(Qt::FlatCap);
    pen.setCurveThreshold(0.05);
    s.path.setFillRule(Qt::WindingFill);
    for (const auto &side : {Side{l.right, 0}, Side{l.up, 90}, Side{l.left, 180}, Side{l.down, 270}}) {
        if (!side.shown)
            continue;
        QPainterPath arc;
        arc.arcMoveTo(middle, side.angle - span / 2);
        arc.arcTo(middle, side.angle - span / 2, span);
        s.path.addPath(pen.createStroke(arc));
    }
    return s;
}
CrosshairShape square(const Layer &l) {
    CrosshairShape s;
    const int from = -(l.size / 2), end = from + l.size, t = std::min(l.thickness, (l.size + 1) / 2);
    s.centre = QPointF(l.size % 2, l.size % 2) / 2;
    s.path.setFillRule(Qt::WindingFill);
    const int piece =
        l.gap ? std::max(0, (l.size - l.gap) / 2) : l.size; // what is left on each side of the opening
    auto line = [&](bool shown, bool flat, int at) {
        if (!shown || !piece)
            return;
        auto add = [&](int start) {
            s.path.addRect(flat ? QRectF(start, at, piece, t) : QRectF(at, start, t, piece));
        };
        add(from);
        if (l.gap)
            add(end - piece);
    };
    line(l.up, true, from);
    line(l.down, true, end - t);
    line(l.left, false, from);
    line(l.right, false, end - t);
    return s;
}
CrosshairShape chevron(const Layer &l) {
    CrosshairShape s;
    s.smooth = true;
    const double half = l.size / 2.0;
    QPainterPath line;
    line.moveTo(-half, l.gap + half);
    line.lineTo(0, l.gap);
    line.lineTo(half, l.gap + half);
    QPainterPathStroker pen;
    pen.setWidth(l.thickness);
    pen.setJoinStyle(Qt::MiterJoin);
    pen.setCapStyle(Qt::FlatCap);
    s.path = pen.createStroke(line);
    // Its tip marks the point aimed at: the outside of the stroke starts at the gap, not its middle.
    s.path.translate(0, l.gap - s.path.boundingRect().top());
    s.path.setFillRule(Qt::WindingFill);
    return s;
}
} // namespace
CrosshairShape crosshairShape(const CrosshairLayer &l) {
    CrosshairShape s;
    switch (l.shape) {
    case Layer::Cross:
        s = cross(l);
        break;
    case Layer::Dot:
        s = dot(l);
        break;
    case Layer::Circle:
        s = circle(l);
        break;
    case Layer::Square:
        s = square(l);
        break;
    case Layer::Chevron:
        s = chevron(l);
        break;
    case Layer::Image:
        break; // drawn from its pixels
    }
    s.smooth = s.smooth || l.rotation % 90;
    return s;
}
} // namespace cf
