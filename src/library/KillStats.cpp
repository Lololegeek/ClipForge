#include "KillStats.h"
#include "ClipModel.h"
#include <QHash>
#include <QMap>
#include <QSqlQuery>
#include <algorithm>
namespace cf {
namespace {
constexpr qint64 kSessionGap = 60 * 60 * 1000, kStreakGap = 10 * 1000, kSameKill = 1500;
struct Record {
    int kills = 0;
    QString game;
    qint64 at = 0;
    void challenge(int n, const QString &g, qint64 t) {
        if (n > kills)
            *this = {n, g, t};
    }
    QVariantMap map() const {
        return kills ? QVariantMap{{"kills", kills}, {"game", game}, {"at", QDateTime::fromMSecsSinceEpoch(at).toString(Qt::ISODate)}}
                     : QVariantMap{};
    }
};
struct GameTally {
    int kills = 0, sessions = 0, best = 0, session = 0, streak = 0;
    qint64 last = 0, sessionStart = 0, streakStart = 0;
};
} // namespace

QVariantMap summarizeKills(QVector<KillEvent> kills, const QDateTime &now) {
    std::stable_sort(kills.begin(), kills.end(), [](const auto &a, const auto &b) { return a.at < b.at; });
    const QDate today = now.date();
    QHash<QString, GameTally> games;
    QMap<QDate, QHash<QString, int>> days;
    Record session, streak, day;
    int week = 0, before = 0, sessions = 0;
    for (const auto &k : kills) {
        auto &g = games[k.game];
        if (!g.kills || k.at - g.last > kSessionGap) {
            g.session = 0;
            g.sessionStart = k.at;
            ++g.sessions;
            ++sessions;
        }
        if (!g.kills || k.at - g.last > kStreakGap) {
            g.streak = 0;
            g.streakStart = k.at;
        }
        g.last = k.at;
        ++g.kills;
        g.best = std::max(g.best, ++g.session);
        session.challenge(g.session, k.game, g.sessionStart);
        streak.challenge(++g.streak, k.game, g.streakStart);
        const QDate date = QDateTime::fromMSecsSinceEpoch(k.at).date();
        ++days[date][k.game];
        const auto age = date.daysTo(today);
        week += age >= 0 && age < 7;
        before += age >= 7 && age < 14;
    }
    auto total = [&](const QDate &date) {
        int n = 0;
        for (int v : days.value(date))
            n += v;
        return n;
    };
    for (auto it = days.cbegin(); it != days.cend(); ++it)
        day.challenge(total(it.key()), {}, it.key().startOfDay().toMSecsSinceEpoch());
    QVariantList fortnight, table;
    for (int back = 13; back >= 0; --back) {
        const QDate date = today.addDays(-back);
        fortnight << QVariantMap{{"date", date.toString(Qt::ISODate)}, {"kills", total(date)}};
    }
    QStringList names = games.keys();
    std::sort(names.begin(), names.end(),
              [&](const QString &a, const QString &b) { return games[a].kills != games[b].kills ? games[a].kills > games[b].kills : a < b; });
    for (const auto &name : names) {
        const auto &g = games[name];
        table << QVariantMap{{"game", name},
                             {"kills", g.kills},
                             {"sessions", g.sessions},
                             {"best", g.best},
                             {"average", double(g.kills) / g.sessions}};
    }
    return {{"total", int(kills.size())}, {"week", week},
            {"before", before},           {"sessions", sessions},
            {"days", fortnight},          {"games", table},
            {"bestSession", session.map()}, {"bestStreak", streak.map()},
            {"bestDay", day.map()}};
}

// ----- Storage: every kill seen, clipped or not. -----
void ClipModel::createKillLog() {
    QSqlQuery q(db_);
    q.exec("CREATE TABLE IF NOT EXISTS kill_log(at INTEGER NOT NULL,game TEXT NOT NULL DEFAULT '')");
    q.exec("CREATE INDEX IF NOT EXISTS kill_log_at ON kill_log(at)");
    // The kills already on the clips are the history so far.
    for (const auto &entry : browse({}, "*", false)) {
        const auto clip = entry.toMap();
        const auto end = QDateTime::fromString(clip["created"].toString(), Qt::ISODateWithMs);
        if (!end.isValid())
            continue;
        for (const auto &k : clip["kills"].toList())
            logKill(end.toMSecsSinceEpoch() - qint64((clip["duration"].toDouble() - k.toDouble()) * 1000), clip["game"].toString());
    }
}
bool ClipModel::logKill(qint64 at, const QString &game) {
    const QString name = game.isNull() ? QString("") : game;
    QSqlQuery q(db_);
    q.prepare("SELECT 1 FROM kill_log WHERE game=? AND at BETWEEN ? AND ? LIMIT 1");
    q.addBindValue(name);
    q.addBindValue(at - kSameKill / 5);
    q.addBindValue(at + kSameKill / 5);
    if (q.exec() && q.next())
        return false; // the same kill, saved in two clips
    q.prepare("INSERT INTO kill_log(at,game) VALUES(?,?)");
    q.addBindValue(at);
    q.addBindValue(name);
    return q.exec();
}
QVariantMap ClipModel::killStats() const {
    QVector<KillEvent> kills;
    QSqlQuery q(db_);
    if (q.exec("SELECT at,game FROM kill_log"))
        while (q.next())
            kills << KillEvent{q.value(0).toLongLong(), q.value(1).toString()};
    const auto now = QDateTime::currentDateTime();
    auto stats = summarizeKills(kills, now);
    // Best clip of the last 7 days: most kills, then a favourite, then the most recent.
    q.prepare("SELECT id FROM clips WHERE created>=? AND " + kKillCount + ">0 ORDER BY " + kKillCount +
              " DESC, favorite DESC, created DESC LIMIT 20");
    q.addBindValue(now.date().addDays(-6).startOfDay().toString(Qt::ISODateWithMs));
    if (q.exec())
        while (q.next()) {
            const auto clip = byId(q.value(0).toInt());
            if (clip["missing"].toBool())
                continue;
            stats["clip"] = clip;
            break;
        }
    return stats;
}
} // namespace cf
