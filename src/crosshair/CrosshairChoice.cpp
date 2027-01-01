#include "CrosshairChoice.h"
#include "CrosshairCaution.h"
namespace cf {
CrosshairChoice chooseCrosshair(const CrosshairPrefs &prefs, const FrontWindow &front) {
    using enum CrosshairChoice::Why;
    if (!prefs.enabled)
        return {Off, {}, {}};
    const auto own = prefs.games.constFind(front.executable.toLower());
    const bool known = own != prefs.games.cend();
    if (front.executable.isEmpty() || front.area.isEmpty() || !(front.game || known))
        return {NoGame, {}, {}};
    const auto level = crosshairCaution(front.executable).level;
    if (level == CrosshairCaution::Forbidden)
        return {Forbidden, {}, {}};
    if (known && own->design == CrosshairGame::kNone)
        return {OffHere, {}, {}};
    if (level == CrosshairCaution::Unclear && (!known || own->design.isEmpty()))
        return {Unclear, {}, {}};
    const QPoint middle(front.area.x() + front.area.width() / 2, front.area.y() + front.area.height() / 2);
    return {Shown, known && !own->design.isEmpty() ? own->design : prefs.current,
            middle + (known ? QPoint(own->x, own->y) : QPoint(prefs.x, prefs.y))};
}
} // namespace cf
