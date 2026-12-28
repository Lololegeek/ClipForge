#include "GameStateCounter.h"
#include <algorithm>
namespace cf {
int GameStateCounter::read(const QJsonObject &state) {
    const auto player = state["player"].toObject(), map = state["map"].toObject(), provider = state["provider"].toObject();
    if (map.isEmpty() || player["activity"].toString() == "menu") {
        kills_ = -1;
        return 0;
    }
    // Counter-Strike shows the watched player once dead: its kills are not ours.
    const QString me = provider["steamid"].toString(), shown = player["steamid"].toString();
    if (!me.isEmpty() && !shown.isEmpty() && me != shown)
        return 0;
    const auto stats = player["match_stats"].toObject();
    const auto value = stats.contains("kills") ? stats["kills"] : player["kills"];
    if (!value.isDouble())
        return 0;
    const QString match = map["name"].toString() + map["matchid"].toString();
    const int kills = value.toInt(), before = match == match_ ? kills_ : -1;
    match_ = match;
    kills_ = kills;
    return before < 0 ? 0 : std::clamp(kills - before, 0, 5);
}
} // namespace cf
