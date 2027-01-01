#include "CrosshairLayer.h"
#include "CrosshairImage.h"
#include <QStringList>
#include <algorithm>
namespace cf {
namespace {
const QStringList &shapeNames() {
    static const QStringList names{"cross", "dot", "circle", "square", "chevron", "image"}; // order of Shape
    return names;
}
int whole(const QJsonObject &o, const char *key, int fallback, int low, int high) {
    const auto v = o[QLatin1String(key)];
    return v.isDouble() ? int(std::clamp(v.toDouble(), double(low), double(high))) : fallback;
}
QColor colour(const QJsonObject &o, const char *key, const QColor &fallback) {
    const auto text = o[QLatin1String(key)].toString();
    const QColor c = text.size() == 7 && text.startsWith('#') ? QColor(text) : QColor();
    return c.isValid() ? c : fallback;
}
} // namespace
QJsonObject CrosshairLayer::json() const {
    const CrosshairLayer d;
    QJsonObject o{{"shape", shapeNames()[shape]}};
#define PUT(x)                                                                                               \
    if (x != d.x)                                                                                            \
    o[#x] = x
    PUT(opacity);
    PUT(size);
    PUT(thickness);
    PUT(gap);
    PUT(rotation);
    PUT(outline);
    PUT(x);
    PUT(y);
    PUT(up);
    PUT(right);
    PUT(down);
    PUT(left);
#undef PUT
    if (color != d.color)
        o["color"] = color.name();
    if (outlineColor != d.outlineColor)
        o["outlineColor"] = outlineColor.name();
    if (!image.isEmpty())
        o["image"] = QString::fromLatin1(image.toBase64());
    return o;
}
CrosshairLayer CrosshairLayer::fromJson(const QJsonObject &o) {
    CrosshairLayer l;
    l.shape = Shape(std::max(0, int(shapeNames().indexOf(o["shape"].toString()))));
    l.color = colour(o, "color", l.color);
    l.outlineColor = colour(o, "outlineColor", l.outlineColor);
    l.opacity = std::clamp(o["opacity"].toDouble(1), 0.05, 1.0);
    l.size = whole(o, "size", l.size, 1, kCrosshairLargest);
    l.thickness = whole(o, "thickness", l.thickness, 1, 40);
    l.gap = whole(o, "gap", l.gap, 0, 100);
    l.rotation = whole(o, "rotation", l.rotation, 0, 359);
    l.outline = whole(o, "outline", l.outline, 0, 10);
    l.x = whole(o, "x", l.x, -200, 200);
    l.y = whole(o, "y", l.y, -200, 200);
    l.up = o["up"].toBool(true);
    l.right = o["right"].toBool(true);
    l.down = o["down"].toBool(true);
    l.left = o["left"].toBool(true);
    if (l.shape == Image)
        l.image = checkedCrosshairImage(QByteArray::fromBase64(o["image"].toString().toLatin1()));
    return l;
}
} // namespace cf
