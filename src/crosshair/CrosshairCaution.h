#pragma once
#include <QString>
namespace cf {
// What the publishers say about crosshairs drawn by another program (checked on 1 January 2027).
struct CrosshairCaution {
    enum Level {
        None,
        Unclear,  // no written rule: off until the player chooses a crosshair for this game
        Forbidden // the publisher says no: never shown there
    };
    Level level = None;
    QString game, text;
};
CrosshairCaution crosshairCaution(const QString &executable);
} // namespace cf
