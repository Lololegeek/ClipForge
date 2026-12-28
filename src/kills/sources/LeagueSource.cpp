#include "LeagueSource.h"
#include <QDateTime>
#include <QJsonArray>
#include <QJsonObject>
namespace cf {
namespace {
constexpr int kPlaying = 1000, kWaiting = 4000; // ms between two questions, in and out of a match
}
LeagueSource::LeagueSource(QObject *parent, QString root) : KillSource(parent), api_(std::move(root), this) {
    timer_.setSingleShot(true);
    connect(&timer_, &QTimer::timeout, this, &LeagueSource::poll);
}
void LeagueSource::start() {
    active_ = true;
    timer_.start(0);
}
void LeagueSource::stop() {
    active_ = false;
    timer_.stop();
    primed_ = false;
    me_.clear();
    lastEvent_ = -1;
}
void LeagueSource::poll() {
    if (waiting_)
        return;
    waiting_ = true;
    if (me_.isEmpty())
        findPlayer();
    api_.get("/liveclientdata/eventdata", [this](QJsonDocument doc) {
        waiting_ = false;
        if (!active_)
            return;
        if (doc.isObject())
            read(doc);
        else { // between two matches
            primed_ = false;
            me_.clear();
            lastEvent_ = -1;
        }
        timer_.start(primed_ ? kPlaying : kWaiting);
    });
}
void LeagueSource::findPlayer() {
    api_.get("/liveclientdata/activeplayer", [this](QJsonDocument doc) {
        const auto player = doc.object();
        const QString id = player["riotId"].toString(player["summonerName"].toString());
        if (id.isEmpty())
            return;
        me_ = {id, id.section('#', 0, 0)};
        // With Riot's streamer mode the events show champions instead of names.
        api_.get("/liveclientdata/playerlist", [this, id](QJsonDocument list) {
            QStringList champions;
            QString mine;
            for (const auto &entry : list.array()) {
                const auto p = entry.toObject();
                champions << p["championName"].toString();
                if (p["riotId"].toString(p["summonerName"].toString()) == id)
                    mine = champions.last();
            }
            if (!mine.isEmpty() && champions.count(mine) == 1)
                me_ << mine;
        });
    });
}
void LeagueSource::read(const QJsonDocument &doc) {
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    for (const auto &entry : doc.object()["Events"].toArray()) {
        const auto e = entry.toObject();
        const qint64 id = e["EventID"].toInteger(-1);
        if (id <= lastEvent_)
            continue;
        if (primed_ && me_.isEmpty())
            return; // the player is not known yet: read these events again next time
        lastEvent_ = id;
        // What happened before ClipForge listened is not in the replay.
        if (primed_ && e["EventName"].toString() == "ChampionKill" && me_.contains(e["KillerName"].toString()))
            emit killed(now - kPlaying / 2);
    }
    primed_ = true;
}
} // namespace cf
