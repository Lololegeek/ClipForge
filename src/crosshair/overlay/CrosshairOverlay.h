#pragma once
#include "../CrosshairStore.h"
#include "CrosshairWindow.h"
#include "FrontGame.h"
#include <QObject>
#include <QTimer>
#include <functional>
#include <optional>
namespace cf {
// Follows the game in front and keeps the right crosshair in its middle. Works on the interface thread: the
// capture never waits for it, and nothing runs while the crosshair is off.
class CrosshairOverlay : public QObject {
    Q_OBJECT
  public:
    using GameTest = std::function<bool(const FrontWindow &)>;
    CrosshairOverlay(const CrosshairStore &store, GameTest isGame, QObject *parent = nullptr);
    void refresh();             // the settings or a crosshair changed
    void tryOut(QPoint centre); // shows the usual crosshair there for a few seconds, whatever is in front
    CrosshairChoice::Why state() const {
        return why_;
    }
    QString game() const {
        return game_;
    } // executable the state is about
  signals:
    void stateChanged();

  private:
    static constexpr int kFollow = 400, kAim = 15, kTryOut = 5000; // ms
    const CrosshairStore &store_;
    GameTest isGame_;
    CrosshairWindow window_;
    QTimer follow_, aim_, trial_;
    // What is on the screen, to change it only when needed.
    struct Drawn {
        CrosshairDesign design;
        QPoint centre;
        bool operator==(const Drawn &) const = default;
    };
    std::optional<Drawn> drawn_;
    CrosshairChoice::Why why_ = CrosshairChoice::Off;
    QString game_;
    void follow();
    void draw(const CrosshairDesign &design, QPoint centre);
    void clear();
    void report(CrosshairChoice::Why why, const QString &game);
};
} // namespace cf
