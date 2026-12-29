#pragma once
#include "editor/EditProject.h"
#include <QQuickPaintedItem>
#include <QVariantMap>
namespace cf {
// Preview of a text of the montage: same drawing as the export, for a frame of the size of the item.
class CaptionItem : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(QVariantMap caption READ caption WRITE setCaption NOTIFY changed)
    Q_PROPERTY(QRectF area READ area NOTIFY areaChanged) // where the letters are
  public:
    explicit CaptionItem(QQuickItem *parent = nullptr);
    QVariantMap caption() const { return values_; }
    void setCaption(const QVariantMap &values);
    QRectF area() const { return area_; }
    void paint(QPainter *painter) override;
  signals:
    void changed();
    void areaChanged();

  protected:
    void geometryChange(const QRectF &now, const QRectF &before) override;

  private:
    QVariantMap values_;
    Caption caption_;
    QRectF area_;
    void measure();
};
} // namespace cf
