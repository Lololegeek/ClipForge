#include "CrosshairDesign.h"
#include <QJsonArray>
namespace cf {
QJsonObject CrosshairDesign::json() const {
    QJsonArray list;
    for (const auto &layer : layers)
        list << layer.json();
    return {{"id", id}, {"name", name}, {"layers", list}};
}
CrosshairDesign CrosshairDesign::fromJson(const QJsonObject &o) {
    CrosshairDesign d;
    d.id = o["id"].toString().left(64);
    d.name = o["name"].toString().simplified().left(40);
    if (d.name.isEmpty())
        d.name = "Mon viseur";
    for (const auto &entry : o["layers"].toArray()) {
        if (d.layers.size() == kMaxLayers)
            break;
        if (entry.isObject())
            d.layers << CrosshairLayer::fromJson(entry.toObject());
    }
    return d;
}
} // namespace cf
