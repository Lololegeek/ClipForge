#include "KillWatcher.h"
#include "platform/WindowCatalog.h"
#include "sources/GameStateConfig.h"
#include "sources/GameStateSource.h"
#include "sources/LeagueSource.h"
#include "sources/MinecraftSource.h"
#include "sources/ScreenSource.h"
#include "sources/WarThunderSource.h"
#include <QDir>
#include <algorithm>
namespace cf {
namespace {
bool isOpen(const QString &program) {
    const auto open = windows();
    return std::any_of(open.cbegin(), open.cend(),
                       [&](const QVariant &w) { return w.toMap()["name"].toString().compare(program, Qt::CaseInsensitive) == 0; });
}
} // namespace
KillWatcher::KillWatcher(bool manageGames, QObject *parent)
    : QObject(parent), manageGames_(manageGames), league_(new LeagueSource(this)), warThunder_(new WarThunderSource(this)),
      minecraft_(new MinecraftSource(this)), screen_(new ScreenSource(this)) {
    for (auto *source : std::initializer_list<KillSource *>{league_, warThunder_, minecraft_, screen_})
        connect(source, &KillSource::killed, this, &KillWatcher::killed);
    connect(screen_, &ScreenSource::wanted, this, &KillWatcher::framesWanted);
}
void KillWatcher::configure(bool enabled, const QStringList &names) {
    if (enabled == enabled_ && names == names_)
        return;
    const auto *game = game_;
    follow(nullptr); // the sources start again with the new names
    const bool toggled = enabled != enabled_;
    enabled_ = enabled;
    names_ = names;
    for (auto *source : std::initializer_list<KillSource *>{league_, warThunder_, minecraft_, screen_})
        source->setNames(names);
    if (toggled)
        setUpGameState();
    if (enabled)
        follow(game);
    emit changed();
}
void KillWatcher::setUpGameState() {
    if (!manageGames_)
        return;
    const auto libraries = gamestate::steamLibraries();
    delete gameState_;
    gameState_ = nullptr;
    if (!enabled_) {
        gamestate::remove(libraries);
        return;
    }
    gameState_ = new GameStateSource(this, gamestate::install(libraries), gamestate::kPort);
    connect(gameState_, &KillSource::killed, this, &KillWatcher::killed);
}
KillSource *KillWatcher::sourceOf(KillMethod method) {
    switch (method) {
    case KillMethod::League: return league_;
    case KillMethod::GameState: return gameState_;
    case KillMethod::WarThunder: return warThunder_;
    case KillMethod::Minecraft: return minecraft_;
    case KillMethod::Screen: return screen_;
    }
    return nullptr;
}
void KillWatcher::follow(const KillGame *game) {
    if (game == game_)
        return;
    if (source_)
        source_->stop();
    game_ = game;
    source_ = game ? sourceOf(game->method) : nullptr;
    if (source_ == screen_ && game)
        screen_->setGame(*game);
    if (source_)
        source_->start();
    if (game)
        qInfo().noquote() << "Kill detection:" << game->title;
    emit changed();
}
void KillWatcher::look(const QString &foreground, const QString &captured) {
    if (!enabled_)
        return;
    // A window captured on its own is all the clips show: the game in front of it does not count.
    const bool alone = !captured.isEmpty();
    const QString program = QDir::fromNativeSeparators(alone ? captured : foreground).section('/', -1);
    const auto *next = killGameOf(program);
    if (next && (!alone || isOpen(program))) {
        executable_ = program;
        follow(next);
    } else if (game_ && (alone || !isOpen(executable_))) { // alt-tab keeps the match going; closing the game ends it
        follow(nullptr);
    }
    screen_->setVisible(game_ && next == game_);
}
void KillWatcher::frames(const QList<QImage> &images, qint64 at) {
    screen_->frames(images, at);
}
QString KillWatcher::status() const {
    if (!enabled_)
        return {};
    if (!game_)
        return "Aucun jeu pris en charge n'est ouvert.";
    if (game_->needsName && names_.isEmpty())
        return game_->title + " est ouvert : écris ton pseudo en jeu pour que tes kills soient reconnus.";
    if (game_->method == KillMethod::Screen && names_.isEmpty())
        return game_->title + " est suivi. Avec ton pseudo en jeu, la détection sera plus fiable.";
    return game_->title + " est suivi.";
}
QVariantList KillWatcher::games() {
    QVariantList list;
    for (const auto &game : killGames())
        list << QVariantMap{{"title", game.title}, {"needsName", game.needsName}};
    return list;
}
} // namespace cf
