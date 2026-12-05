#include "Controller.h"
#include "integrations/DiscordPresence.h"
#include "platform/WindowCatalog.h"
#include <QFileInfo>
#ifndef CF_DISCORD_APP_ID
#define CF_DISCORD_APP_ID ""
#endif
namespace cf {
void Controller::startPresence() {
    presence_ = std::make_unique<DiscordPresence>(QStringLiteral(CF_DISCORD_APP_ID));
    if (!presence_->configured())
        return;
    connect(&detection_, &QTimer::timeout, this, &Controller::updatePresence);
    QTimer::singleShot(0, this, &Controller::updatePresence);
}
void Controller::updatePresence() {
    if (!settings_.discordPresence || quitting_) {
        presence_->clear();
        presenceExe_.clear();
        return;
    }
    presence_->show(presenceGame());
}
// Game shown on Discord: the active profile, otherwise a game in the foreground. Alt-tabbing out keeps it
// until its window is gone, like Medal; without a game the presence just says "Clippe avec ClipForge".
QString Controller::presenceGame() {
    if (!game_.isEmpty())
        return game_;
    const QString exe = foregroundExecutable();
    const QString key = exe.toLower();
    if (!exe.isEmpty()) {
        auto it = presenceTitles_.constFind(key);
        if (it == presenceTitles_.cend()) {
            const auto profile = stored().profiles.value(key).toObject();
            QString title;
            if (!profile.isEmpty())
                title = profile["name"].toString();
            else if (looksLikeGame(exe, false))
                title = programTitle(exe);
            it = presenceTitles_.insert(key, title);
        }
        if (!it->isEmpty()) {
            presenceExe_ = key;
            return *it;
        }
    }
    if (presenceExe_.isEmpty())
        return {};
    for (const auto &w : windows())
        if (w.toMap()["executable"].toString().toLower() == presenceExe_)
            return presenceTitles_.value(presenceExe_);
    presenceExe_.clear();
    return {};
}
} // namespace cf
