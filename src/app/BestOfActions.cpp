// Best-of: the kills of a play session put together in one video, on request or when the game is closed.
#include "Controller.h"
#include "Overlay.h"
#include "library/BestOf.h"
#include "platform/WindowCatalog.h"
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
namespace cf {
namespace {
constexpr int kFps = 60;
constexpr int kClosedChecks = 3;       // the window of a game can vanish for a moment while it loads
constexpr int kLastClipDelayMs = 15000; // the last clip may still be on its way to the library
} // namespace
void Controller::connectBestOf() {
    connect(&bestOf_, &SlideshowExport::progress, this, [this](double v) {
        bestOfProgress_ = v;
        emit bestOfChanged();
    });
    connect(&bestOf_, &SlideshowExport::finished, this, [this](QString path, bool ok, QString error) {
        emit bestOfChanged();
        if (!ok) {
            if (error == "Export annulé.")
                error.clear();
            else
                notify("Best-of impossible : " + error, true, false);
            emit bestOfFinished({}, error);
            return;
        }
        lastExport_ = path;
        jobs_.import(path, bestOfGame_, true);
        notify("Best-of prêt : " + QFileInfo(path).fileName() + " (cliquez pour l'ouvrir)", false, false);
        notifyClip_ = path;
        emit bestOfFinished(path, {});
    });
    connect(&detection_, &QTimer::timeout, this, &Controller::watchSessionEnd);
}
bool Controller::makeBestOf(QVariantList ids) {
    if (bestOf_.busy()) {
        notify("Un best-of est déjà en préparation.", true);
        return false;
    }
    QVariantList clips;
    for (const auto &id : ids)
        clips << library_.byId(id.toInt());
    auto moments = bestMoments(clips);
    if (moments.isEmpty()) {
        notify("Aucun kill dans ces clips : rien à mettre dans un best-of.", true);
        return false;
    }
    bestOfGame_ = moments.first().toMap()["game"].toString();
    for (auto &entry : moments) { // FFmpeg reads a .cfclip through its cached .mkv, like the players
        auto m = entry.toMap();
        m["path"] = playable(m["path"].toString());
        entry = m;
    }
    QString name = "Best-of " + bestOfGame_ + " " + QDateTime::currentDateTime().toString("yyyy-MM-dd HH'h'mm");
    name.remove(QRegularExpression(R"([<>:"/\\|?*])"));
    bestOfProgress_ = 0;
    if (!bestOf_.start(moments, {}, freeName(QDir(exportsFolder()), name.simplified(), "mp4"), kFps)) {
        notify("Impossible de préparer le best-of.", true);
        return false;
    }
    emit bestOfChanged();
    return true;
}
void Controller::watchSessionEnd() {
    if (sessionProgram_.isEmpty())
        return;
    if (!stored().bestOfAuto || quitting_) {
        sessionProgram_.clear();
        return;
    }
    if (foregroundExecutable().compare(sessionProgram_, Qt::CaseInsensitive) != 0) {
        for (const auto &w : windows())
            if (w.toMap()["executable"].toString().compare(sessionProgram_, Qt::CaseInsensitive) == 0) {
                closedChecks_ = 0;
                return;
            }
        if (++closedChecks_ < kClosedChecks)
            return;
        const qint64 since = sessionStart_;
        const QString game = sessionGame_;
        sessionProgram_.clear();
        QTimer::singleShot(kLastClipDelayMs, this, [this, since, game] { finishSession(since, game); });
    }
    closedChecks_ = 0;
}
void Controller::finishSession(qint64 since, const QString &game) {
    QVariantList ids;
    int kills = 0;
    for (const auto &entry : library_.browse({}, game, false)) {
        const auto clip = entry.toMap();
        if (QDateTime::fromString(clip["created"].toString(), Qt::ISODateWithMs).toMSecsSinceEpoch() < since)
            break; // newest first
        ids << clip["id"];
        kills += int(clip["kills"].toList().size());
    }
    if (kills > 1 && makeBestOf(ids))
        toast("Best-of en préparation", game, Overlay::Info);
}
} // namespace cf
