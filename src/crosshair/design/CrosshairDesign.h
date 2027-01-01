#pragma once
#include "CrosshairLayer.h"
#include <QVector>
namespace cf {
// A crosshair: shapes drawn one over the other, the first one at the bottom.
struct CrosshairDesign {
    static constexpr int kMaxLayers = 8;
    QString id, name;
    QVector<CrosshairLayer> layers;
    QJsonObject json() const;
    static CrosshairDesign fromJson(const QJsonObject &o);
    bool operator==(const CrosshairDesign &) const = default;
};
} // namespace cf
