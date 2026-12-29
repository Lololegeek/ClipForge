#include "CaptionItem.h"
#include "editor/CaptionPainter.h"
#include <QImage>
namespace cf {
CaptionItem::CaptionItem(QQuickItem *parent) : QQuickPaintedItem(parent) {
    setAntialiasing(true);
}
void CaptionItem::setCaption(const QVariantMap &v) {
    if (v == values_)
        return;
    values_ = v;
    caption_.text = v["text"].toString();
    caption_.y = v.value("y", 0.82).toDouble();
    caption_.size = v.value("size", 0.06).toDouble();
    caption_.style = v["style"].toInt();
    measure();
    update();
    emit changed();
}
void CaptionItem::geometryChange(const QRectF &now, const QRectF &before) {
    QQuickPaintedItem::geometryChange(now, before);
    if (now.size() != before.size())
        measure();
}
void CaptionItem::measure() {
    QImage nothing(1, 1, QImage::Format_ARGB32_Premultiplied);
    QPainter painter(&nothing);
    const auto area = width() > 0 && height() > 0 ? paintCaption(painter, QRectF(0, 0, width(), height()), caption_) : QRectF();
    if (area == area_)
        return;
    area_ = area;
    emit areaChanged();
}
void CaptionItem::paint(QPainter *painter) {
    paintCaption(*painter, QRectF(0, 0, width(), height()), caption_);
}
} // namespace cf
