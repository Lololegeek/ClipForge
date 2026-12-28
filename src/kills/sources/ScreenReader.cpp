#include "ScreenReader.h"
namespace cf {
namespace {
// Text of a kill feed is about 1.4 % of the picture height; Windows reads it best from 25 px or so.
double enlargement(const QImage &region) {
    return region.height() < 450 ? 2.0 : region.height() < 650 ? 1.5 : 1.0;
}
} // namespace
void ScreenReader::reset(const QStringList &names) {
    feed_.clear();
    feed_.setNames(names);
    last_.clear();
    words_.clear();
}
void ScreenReader::read(const QList<QImage> &images, bool banner, qint64 at) {
    if (!text_) {
        text_ = std::make_unique<TextReader>();
        if (!text_->available())
            qWarning("Text recognition unavailable: kills cannot be read on screen");
    }
    if (last_.size() != images.size()) {
        last_ = QList<QImage>(images.size());
        words_ = QList<QList<TextWord>>(images.size());
    }
    for (qsizetype i = 0; i < images.size(); ++i)
        if (images[i] != last_[i]) { // a still picture says the same thing
            words_[i] = text_->read(images[i], enlargement(images[i]));
            last_[i] = images[i];
        }
    auto feeds = words_;
    const auto announced = banner && !feeds.isEmpty() ? feeds.takeLast() : QList<TextWord>();
    for (const qint64 kill : feed_.read(feeds, announced, at))
        emit killed(kill);
    emit done();
}
} // namespace cf
