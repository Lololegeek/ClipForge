#pragma once
#include <QJsonObject>
#include <QString>
namespace cf {
// Kills in the states posted by Counter-Strike 2 and Dota 2 (Game State Integration).
class GameStateCounter {
  public:
    // New kills of the player since the previous state. Spectating someone, menus and replays give none.
    int read(const QJsonObject &state);

  private:
    QString match_;
    int kills_ = -1; // -1: nothing known yet for this match
};
} // namespace cf
