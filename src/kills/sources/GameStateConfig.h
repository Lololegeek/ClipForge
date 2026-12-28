#pragma once
#include <QString>
#include <QStringList>
namespace cf::gamestate {
inline constexpr quint16 kPort = 47321;
// Folders of the Steam libraries on this PC.
QStringList steamLibraries();
QStringList parseLibraries(const QString &vdf);
// Writes the small text file with which Counter-Strike 2 and Dota 2 send their state to ClipForge, in each
// library where they are installed. Returns the token the games will send with it.
QString install(const QStringList &libraries);
// Removes only the files written by install().
void remove(const QStringList &libraries);
} // namespace cf::gamestate
