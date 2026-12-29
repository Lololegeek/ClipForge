#pragma once
#include <QDateTime>
#include <QVariantMap>
#include <QVector>
namespace cf {
struct KillEvent {
    qint64 at; // epoch ms
    QString game;
};
// Numbers of the Stats page:
//   total, week (last 7 days, today included), before (the 7 days before them), sessions,
//   days: kills of the last 14 days, oldest first: [{date, kills}]
//   games: [{game, kills, sessions, best, average}], most kills first
//   bestSession / bestStreak / bestDay: {kills, game, at} or empty
// A session ends after an hour without a kill; a streak, after 10 seconds.
QVariantMap summarizeKills(QVector<KillEvent> kills, const QDateTime &now);
} // namespace cf
