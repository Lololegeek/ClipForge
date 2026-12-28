#pragma once
#include <QString>
#include <QStringList>
namespace cf {
// Lines written by the games themselves.

// Minecraft log: the player announced at startup ("Setting user: Name"), or empty.
QString minecraftUser(const QString &line);
// Minecraft log: true for the death message of someone killed by one of these players (French and English).
bool minecraftKill(const QString &line, const QStringList &names);
// War Thunder battle log: true for "Name (vehicle) destroyed Other (vehicle)".
bool warThunderKill(const QString &message, const QStringList &names);
} // namespace cf
