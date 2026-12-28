#include "WarThunderSource.h"
#include "kills/KillText.h"
#include <QDateTime>
#include <QJsonArray>
#include <QJsonObject>
namespace cf {
namespace {
constexpr int kPlaying = 1000, kWaiting = 4000;
}
WarThunderSource::WarThunderSource(QObject *parent, QString root) : KillSource(parent), api_(std::move(root), this) {
    timer_.setSingleShot(true);
    connect(&timer_, &QTimer::timeout, this, &WarThunderSource::poll);
}
void WarThunderSource::start() {
    active_ = true;
    timer_.start(0);
}
void WarThunderSource::stop() {
    active_ = false;
    timer_.stop();
    primed_ = false;
    last_ = 0;
}
void WarThunderSource::poll() {
    if (waiting_)
        return;
    waiting_ = true;
    api_.get(QString("/hudmsg?lastEvt=0&lastDmg=%1").arg(last_), [this](QJsonDocument doc) {
        waiting_ = false;
        if (!active_)
            return;
        const bool answered = doc.isObject();
        for (const auto &entry : doc.object()["damage"].toArray()) {
            const auto message = entry.toObject();
            const qint64 id = message["id"].toInteger();
            if (id <= last_)
                continue;
            last_ = id;
            if (primed_ && warThunderKill(message["msg"].toString(), names_))
                emit killed(QDateTime::currentMSecsSinceEpoch() - kPlaying / 2);
        }
        primed_ = answered;
        if (!answered)
            last_ = 0;
        timer_.start(answered ? kPlaying : kWaiting);
    });
}
} // namespace cf
