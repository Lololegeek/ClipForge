// Kill detection seen from the application: when to look, what to do with a kill.
#include "Controller.h"
#include "kills/PlayerName.h"
#include "platform/WindowCatalog.h"
#include <QDateTime>
namespace cf {
void Controller::startKillWatch() {
    // An instance with its own data folder must not touch the files of the user's games.
    kills_ = new KillWatcher(!QCoreApplication::arguments().contains("--data-dir"), this);
    connect(kills_, &KillWatcher::killed, this, &Controller::killSeen);
    connect(kills_, &KillWatcher::changed, this, &Controller::killsChanged);
    connect(kills_, &KillWatcher::framesWanted, engine_, &ObsEngine::grab);
    connect(engine_, &ObsEngine::frames, kills_, &KillWatcher::frames);
    connect(&detection_, &QTimer::timeout, this, [this] {
        // In window and game mode the selector ends with the program that is captured.
        kills_->look(foregroundExecutable(), settings_.mode == "display" ? QString() : settings_.target.section(':', 2));
    });
    burstTimer_.setInterval(250);
    connect(&burstTimer_, &QTimer::timeout, this, &Controller::clipBurst);
    configureKills();
}
void Controller::configureKills() {
    if (!kills_)
        return;
    const auto &s = stored();
    kills_->configure(s.killDetection, playerNames(s.playerNames));
    burst_.setRules({s.killMinimum, s.killBefore, s.killAfter, settings_.replaySeconds});
    if (!s.killDetection || !s.killAutoClip)
        burst_.clear();
}
void Controller::killSeen(qint64 at) {
    if (state_ != "Buffering" && state_ != "Recording" && state_ != "Saving")
        return;
    const auto now = QDateTime::currentMSecsSinceEpoch();
    killTimes_.removeIf([&](qint64 t) { return now - t > (settings_.replaySeconds + 10) * 1000LL; });
    killTimes_ << at;
    qInfo().noquote() << "Kill:" << kills_->game();
    if (!stored().killAutoClip)
        return;
    configureKills(); // a game profile may have changed the length of the replay
    burst_.add(at);
    burstTimer_.start();
}
void Controller::clipBurst() {
    if (state_ == "Saving" || (saveGate_.isValid() && saveGate_.elapsed() < 1500))
        return; // another clip is being written: this one follows
    if (state_ != "Buffering" && state_ != "Recording")
        burst_.clear();
    if (const auto clip = burst_.take(QDateTime::currentMSecsSinceEpoch()))
        requestClip(std::max(5.0, clip->seconds), clip->kills > 1 ? QString("%1 kills").arg(clip->kills) : QString("Kill détecté"));
    if (!burst_.pending())
        burstTimer_.stop();
}
} // namespace cf
