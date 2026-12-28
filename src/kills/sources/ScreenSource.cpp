#include "ScreenSource.h"
#include "ScreenReader.h"
namespace cf {
namespace {
constexpr int kInterval = 700; // ms between two looks; a line stays about 5 s
constexpr int kSoon = 350;     // the same just after a kill, for the ones that follow it
constexpr int kLost = 4000;    // ms after which a picture is no longer expected
} // namespace
ScreenSource::ScreenSource(QObject *parent) : KillSource(parent), reader_(new ScreenReader) {
    reader_->moveToThread(&thread_);
    connect(&thread_, &QThread::finished, reader_, &QObject::deleteLater);
    connect(reader_, &ScreenReader::killed, this, &KillSource::killed);
    connect(reader_, &ScreenReader::done, this, [this](bool lively) {
        busy_ = false;
        if (const int next = lively ? kSoon : kInterval; timer_.interval() != next)
            timer_.setInterval(next);
    });
    thread_.setObjectName("Lecture des kills");
    timer_.setInterval(kInterval);
    connect(&timer_, &QTimer::timeout, this, &ScreenSource::ask);
}
ScreenSource::~ScreenSource() {
    thread_.quit();
    thread_.wait();
    if (!thread_.isFinished()) // never started: finished() did not delete it
        delete reader_;
}
void ScreenSource::setGame(const KillGame &game) {
    game_ = game;
}
void ScreenSource::start() {
    if (!thread_.isRunning())
        thread_.start(QThread::LowPriority); // the game comes first
    QMetaObject::invokeMethod(reader_, [reader = reader_, names = names_, white = game_.whiteText] { reader->reset(names, white); });
    busy_ = false;
    timer_.start();
}
void ScreenSource::stop() {
    timer_.stop();
}
void ScreenSource::ask() {
    if (!visible_ || (busy_ && asked_.isValid() && asked_.elapsed() < kLost))
        return;
    auto regions = game_.feeds;
    if (names_.isEmpty())
        regions.clear(); // without a name only the banner can be used
    if (!game_.banner.isEmpty())
        regions << game_.banner;
    if (regions.isEmpty())
        return;
    busy_ = true;
    asked_.restart();
    emit wanted(regions);
}
void ScreenSource::frames(const QList<QImage> &images, qint64 at) {
    if (!timer_.isActive() || !busy_)
        return;
    QMetaObject::invokeMethod(reader_, [reader = reader_, images, banner = !game_.banner.isEmpty(), at] { reader->read(images, banner, at); });
}
} // namespace cf
