#include "KillGames.h"
#include <QDir>
namespace cf {
const QList<KillGame> &killGames() {
    using enum KillMethod;
    static const QRectF right(0.60, 0.02, 0.40, 0.36), left(0, 0.36, 0.38, 0.46), centre(0.28, 0.54, 0.44, 0.30);
    static const QList<KillGame> games{
        {"League of Legends", {"league of legends.exe"}, League},
        {"Counter-Strike 2", {"cs2.exe"}, GameState},
        {"Dota 2", {"dota2.exe"}, GameState},
        {"War Thunder", {"aces.exe"}, WarThunder, {}, {}, true},
        {"Minecraft Java", {"javaw.exe", "java.exe"}, Minecraft},
        {"Valorant", {"valorant-win64-shipping.exe"}, Screen, {right}, {}, true, true},
        {"Fortnite", {"fortniteclient-win64-shipping.exe"}, Screen, {left}, centre},
        {"Apex Legends", {"r5apex.exe", "r5apex_dx12.exe"}, Screen, {right}, centre},
        {"Overwatch 2", {"overwatch.exe"}, Screen, {right}, centre},
        {"PUBG", {"tslgame.exe"}, Screen, {right}, centre},
        {"Marvel Rivals", {"marvel-win64-shipping.exe"}, Screen, {right}, {}, true},
        {"Rainbow Six Siege", {"rainbowsix.exe", "rainbowsix_vulkan.exe", "rainbowsix_dx11.exe"}, Screen, {right}, {}, true},
        {"Call of Duty", {"cod.exe"}, Screen, {left}, {}, true},
        {"The Finals", {"discovery.exe"}, Screen, {right}, {}, true},
        {"Battlefield", {"bf6.exe", "bf2042.exe", "bfv.exe", "bf1.exe"}, Screen, {right, left}, {}, true},
        {"Delta Force", {"deltaforceclient-win64-shipping.exe"}, Screen, {right, left}, {}, true},
        {"Halo Infinite", {"haloinfinite.exe"}, Screen, {left}, {}, true},
        {"Team Fortress 2", {"tf_win64.exe", "tf.exe"}, Screen, {right}, {}, true},
        {"Garry's Mod", {"gmod.exe"}, Screen, {right}, {}, true},
    };
    return games;
}
const KillGame *killGameOf(const QString &executable) {
    const QString name = QDir::fromNativeSeparators(executable).section('/', -1).toLower();
    if (!name.isEmpty())
        for (const auto &game : killGames())
            if (game.executables.contains(name))
                return &game;
    return nullptr;
}
} // namespace cf
