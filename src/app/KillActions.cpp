// Kill detection seen from the application: when to look, what to do with a kill.
#include "Controller.h"
#include "kills/KillGames.h"
#include "kills/PlayerName.h"
#include "platform/WindowCatalog.h"
#include <QDateTime>
namespace cf {
namespace {
constexpr int kLag = 2; // seconds between a kill and its confirmation, at worst
}
void Controller::startKillWatch() {
    // An instance with its own data folder must not touch the files of the user's games.
    kills_ = new KillWatcher(!QCoreApplication::arguments().contains("--data-dir"), this);
    connect(kills_, &KillWatcher::killed, this, &Controller::killSeen);
    connect(kills_, &KillWatcher::changed, this, &Controller::killsChanged);
    connect(kills_, &KillWatcher::framesWanted, engine_, &ObsEngine::grab);
    connect(engine_, &ObsEngine::frames, kills_, &KillWatcher::frames);
    connect(&detection_, &QTimer::timeout, this, [this] {
        // In window and game mode the selector ends with the program that is captured.
        const QString program = foregroundExecutable();
        if (program != killProgram_ && killGameOf(program)) {
            killProgram_ = program;
            killTitle_ = programTitle(program);
        }
        kills_->look(program, settings_.mode == "display" ? QString() : settings_.target.section(':', 2));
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
    burst_.setRules({s.killMinimum, s.killBefore, s.killAfter, settings_.bufferSeconds(), kLag});
    if (!s.killDetection || !s.killAutoClip)
        burst_.clear();
}
void Controller::killSeen(qint64 at) {
    library_.logKill(at, killClipGame()); // even without the replay, for the statistics
    if (state_ != "Buffering" && state_ != "Recording" && state_ != "Saving")
        return;
    const auto now = QDateTime::currentMSecsSinceEpoch();
    killTimes_.removeIf([&](qint64 t) { return now - t > (settings_.bufferSeconds() + 10) * 1000LL; });
    killTimes_ << at;
    qInfo().noquote() << "Kill:" << kills_->game();
    if (sessionProgram_.isEmpty() && !killProgram_.isEmpty()) {
        sessionProgram_ = killProgram_;
        sessionGame_ = killClipGame();
        sessionStart_ = at;
        closedChecks_ = 0;
    }
    if (!stored().killAutoClip || at <= lastClipAt_ - 1000) // this kill is already in the last clip
        return;
    configureKills(); // a game profile may have changed the length of the replay
    burst_.add(at);
    burstTimer_.start();
}
// Not currentGameName(): the user may have left the game for another window since the kill.
QString Controller::killClipGame() const {
    if (!game_.isEmpty())
        return game_;
    const auto *seen = killGameOf(killProgram_);
    return seen && seen->title == kills_->game() ? killTitle_ : kills_->game();
}
void Controller::clipBurst() {
    if (state_ == "Saving" || (saveGate_.isValid() && saveGate_.elapsed() < 1500))
        return; // another clip is being written: this one follows
    if (state_ != "Buffering" && state_ != "Recording")
        burst_.clear();
    if (const auto clip = burst_.take(QDateTime::currentMSecsSinceEpoch()))
        requestClip(std::max(5.0, clip->seconds), clip->kills > 1 ? QString("%1 kills").arg(clip->kills) : QString("Kill détecté"), killClipGame());
    if (!burst_.pending())
        burstTimer_.stop();
}
} // namespace cf
