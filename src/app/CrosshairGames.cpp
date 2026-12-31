#include "CrosshairGames.h"
#include "Controller.h"
#include <memory>
namespace cf {
CrosshairOverlay::GameTest crosshairGameTest(const Controller &controller) {
    // Asked several times a second, and the answer reads the disk: each program is examined once.
    auto seen = std::make_shared<QHash<std::pair<QString, bool>, bool>>();
    return [&controller, seen](const FrontWindow &front) {
        const std::pair key{front.executable, front.fullscreen};
        auto it = seen->constFind(key);
        if (it == seen->cend())
            it = seen->insert(key, Controller::looksLikeGame(front.executable, front.fullscreen));
        return *it || controller.config()["profiles"].toMap().contains(front.executable.toLower());
    };
}
} // namespace cf
