#include "CrosshairOverlay.h"
#include "../design/CrosshairPainter.h"
#include "AimButton.h"
#include <utility>
namespace cf {
CrosshairOverlay::CrosshairOverlay(const CrosshairStore &store, GameTest isGame, QObject *parent)
    : QObject(parent), store_(store), isGame_(std::move(isGame)) {
    follow_.setInterval(kFollow);
    connect(&follow_, &QTimer::timeout, this, &CrosshairOverlay::follow);
    aim_.setInterval(kAim);
    aim_.setTimerType(Qt::PreciseTimer);
    connect(&aim_, &QTimer::timeout, this, [this] { window_.setVeiled(aimButtonDown()); });
    trial_.setSingleShot(true);
    trial_.setInterval(kTryOut);
    connect(&trial_, &QTimer::timeout, this, &CrosshairOverlay::refresh);
}
void CrosshairOverlay::refresh() {
    if (store_.prefs.enabled)
        follow_.start();
    else
        follow_.stop();
    follow();
}
void CrosshairOverlay::tryOut(QPoint centre) {
    aim_.stop();
    window_.setVeiled(false);
    draw(store_.current(), centre);
    trial_.start();
}
void CrosshairOverlay::follow() {
    if (trial_.isActive())
        return;
    auto front = store_.prefs.enabled ? frontWindow() : FrontWindow{};
    front.game = !front.executable.isEmpty() && isGame_(front);
    const auto choice = chooseCrosshair(store_.prefs, front);
    report(choice.why, front.executable);
    if (choice.why != CrosshairChoice::Shown)
        return clear();
    const auto *design = store_.find(choice.design);
    draw(design ? *design : store_.current(), choice.centre);
    if (store_.prefs.hideOnAim && !aim_.isActive()) {
        aim_.start();
    } else if (!store_.prefs.hideOnAim && aim_.isActive()) {
        aim_.stop();
        window_.setVeiled(false);
    }
}
void CrosshairOverlay::draw(const CrosshairDesign &design, QPoint centre) {
    const Drawn next{design, centre};
    if (drawn_ == next)
        return window_.raise(); // some games put themselves back on top
    if (window_.show(paintCrosshair(design), centre))
        drawn_ = next;
}
void CrosshairOverlay::clear() {
    aim_.stop();
    window_.close();
    drawn_.reset();
}
void CrosshairOverlay::report(CrosshairChoice::Why why, const QString &game) {
    // Back in ClipForge, the page still says what happened in the last game.
    if (why == CrosshairChoice::NoGame && store_.prefs.enabled && why_ != CrosshairChoice::Off)
        return;
    if (why_ == why && game_ == game)
        return;
    why_ = why;
    game_ = game;
    emit stateChanged();
}
} // namespace cf
