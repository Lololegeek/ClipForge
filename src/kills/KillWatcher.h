#pragma once
#include "KillGames.h"
#include <QImage>
#include <QObject>
#include <QStringList>
#include <QVariantList>
namespace cf {
class KillSource;
class ScreenSource;
// Chooses how to follow the game being played, and says when the player makes a kill.
class KillWatcher : public QObject {
    Q_OBJECT
  public:
    // manageGames: may write the Game State Integration file of the Steam games.
    KillWatcher(bool manageGames, QObject *parent);
    void configure(bool enabled, const QStringList &names);
    // foreground: program in front. captured: program whose window is captured on its own, if any.
    // Called every few seconds.
    void look(const QString &foreground, const QString &captured);
    void frames(const QList<QImage> &images, qint64 at);
    // Game being followed, or empty.
    QString game() const {
        return game_ ? game_->title : QString();
    }
    // One line for the settings page.
    QString status() const;
    // Supported games: {title, needsName}.
    static QVariantList games();
  signals:
    void killed(qint64 at);
    void framesWanted(QList<QRectF> regions);
    void changed();

  private:
    void follow(const KillGame *game);
    void setUpGameState();
    KillSource *sourceOf(KillMethod method);
    bool enabled_ = false, manageGames_;
    QStringList names_;
    QString token_, executable_;
    const KillGame *game_ = nullptr;
    KillSource *source_ = nullptr, *league_, *warThunder_, *minecraft_, *gameState_ = nullptr;
    ScreenSource *screen_;
};
} // namespace cf
