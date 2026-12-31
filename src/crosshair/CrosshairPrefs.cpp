#include "CrosshairPrefs.h"
#include "hotkeys/GlobalHotkeys.h"
#include <algorithm>
namespace cf {
namespace {
constexpr int kFarthest = 1000;
int offset(const QJsonValue &v) {
    return std::clamp(v.toInt(), -kFarthest, kFarthest);
}
} // namespace
QJsonObject CrosshairPrefs::json() const {
    QJsonObject list;
    for (auto it = games.begin(); it != games.end(); ++it)
        list[it.key()] = QJsonObject{{"name", it->name}, {"design", it->design}, {"x", it->x}, {"y", it->y}};
    return {{"enabled", enabled}, {"hideOnAim", hideOnAim}, {"hotkey", hotkey}, {"x", x}, {"y", y},
            {"current", current}, {"games", list}};
}
CrosshairPrefs CrosshairPrefs::fromJson(const QJsonObject &o) {
    CrosshairPrefs p;
    p.enabled = o["enabled"].toBool();
    p.hideOnAim = o["hideOnAim"].toBool();
    const int key = o["hotkey"].toInt();
    p.hotkey = key && hotkey::valid(key) ? key : 0;
    p.x = offset(o["x"]);
    p.y = offset(o["y"]);
    p.current = o["current"].toString(p.current);
    const auto list = o["games"].toObject();
    for (auto it = list.begin(); it != list.end(); ++it) {
        const auto g = it->toObject();
        if (!it.key().isEmpty())
            p.games[it.key().toLower()] = {g["name"].toString(), g["design"].toString(), offset(g["x"]),
                                           offset(g["y"])};
    }
    return p;
}
} // namespace cf
