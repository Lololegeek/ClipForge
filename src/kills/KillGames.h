#pragma once
#include <QList>
#include <QRectF>
#include <QString>
#include <QStringList>
namespace cf {
// How ClipForge learns about the kills of a game. Nothing is ever read from, or written to, the game's memory.
enum class KillMethod {
    League,     // Riot's Live Client Data API, local
    GameState,  // Valve's Game State Integration: the game posts its state to ClipForge
    WarThunder, // the game's own local web page
    Minecraft,  // the chat, from the game's log
    Screen      // the kill feed, read in the captured picture
};
struct KillGame {
    QString title;
    QStringList executables; // lower-case file names
    KillMethod method;
    // Screen only, as fractions of the picture: where the kill feed is, and where "Eliminated X" shows up.
    QList<QRectF> feeds{};
    QRectF banner{};
    // The player's name is required (otherwise the game tells who is playing, or the banner is enough).
    bool needsName = false;
    bool whiteText = false; // names in white on a coloured strip, whatever the team
};
const QList<KillGame> &killGames();
// The supported game of an executable path, or nullptr.
const KillGame *killGameOf(const QString &executable);
} // namespace cf
