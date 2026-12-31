#pragma once
#include <QImage>
#include <QQuickPaintedItem>
#include <QVariantMap>
namespace cf {
// A crosshair in the interface, with the very pixels of the game, centred in the item.
class CrosshairItem : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(QVariantMap design READ design WRITE setDesign NOTIFY changed)
    // Size of a game pixel. 0: as big as the item allows, at most 2.
    Q_PROPERTY(double zoom READ zoom WRITE setZoom NOTIFY changed)
  public:
    explicit CrosshairItem(QQuickItem *parent = nullptr);
    QVariantMap design() const {
        return values_;
    }
    void setDesign(const QVariantMap &values);
    double zoom() const {
        return zoom_;
    }
    void setZoom(double zoom);
    void paint(QPainter *painter) override;
  signals:
    void changed();

  private:
    QVariantMap values_;
    QImage picture_;
    double zoom_ = 1;
};
} // namespace cf
