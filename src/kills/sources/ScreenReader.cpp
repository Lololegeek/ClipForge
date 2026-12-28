#include "ScreenReader.h"
#include "TextLook.h"
#include <algorithm>
namespace cf {
namespace {
// Text of a kill feed is about 1.4 % of the picture height: the larger the picture, the less it is enlarged.
double enlargement(const QImage &region) {
    return region.height() < 450 ? 1.0 : region.height() < 650 ? 0.75 : 0.5;
}
} // namespace
void ScreenReader::reset(const QStringList &names, bool whiteText) {
    feed_.clear();
    feed_.setNames(names);
    regions_.clear();
    whiteText_ = whiteText;
    scan_ = 0;
}
void ScreenReader::read(const QList<QImage> &images, bool banner, qint64 at) {
    if (!text_) {
        text_ = std::make_unique<TextReader>();
        if (!text_->available())
            qWarning("Text recognition unavailable: kills cannot be read on screen");
    }
    if (regions_.size() != images.size())
        regions_ = QList<Region>(images.size());
    const auto &looks = textLooks(whiteText_);
    const auto &look = looks[scan_++ % looks.size()];
    QList<QList<TextWord>> feeds;
    for (qsizetype i = 0; i < images.size(); ++i) {
        auto &region = regions_[i];
        if (images[i] != region.picture) {
            region.picture = images[i];
            region.looks = 0;
        }
        if (region.looks < 2 * looks.size()) { // then a still picture has said everything it can
            region.words = text_->read(look.apply(images[i]), std::max(1.0, look.scale * enlargement(images[i])));
            ++region.looks;
        }
        feeds << region.words;
    }
    const auto announced = banner && !feeds.isEmpty() ? feeds.takeLast() : QList<TextWord>();
    for (const qint64 kill : feed_.read(feeds, announced, at))
        emit killed(kill);
    emit done(feed_.lively());
}
} // namespace cf
