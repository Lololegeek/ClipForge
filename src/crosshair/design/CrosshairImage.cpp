#include "CrosshairImage.h"
#include "CrosshairMargins.h"
#include <QBuffer>
#include <QFileInfo>
#include <QImageReader>
#include <algorithm>
namespace cf {
CrosshairPicture importCrosshairImage(const QString &file, QString *error) {
    const auto refuse = [&](const char *why) {
        if (error)
            *error = QFileInfo(file).fileName() + " : " + why;
        return CrosshairPicture{};
    };
    QImageReader reader(file);
    reader.setAutoTransform(true);
    reader.setDecideFormatFromContent(true); // pictures from the web often have the wrong extension
    const QImage whole = reader.read();
    if (whole.isNull())
        return refuse("image illisible, essaie un PNG.");
    QImage picture = withoutEmptyMargins(whole);
    if (picture.isNull())
        return refuse("image entièrement transparente.");
    const int longest = std::max(picture.width(), picture.height());
    CrosshairPicture out;
    out.size = std::max(1, picture.width() * std::min(longest, kCrosshairLargest) / longest);
    if (longest > kCrosshairImageSide)
        picture = picture.scaled(kCrosshairImageSide, kCrosshairImageSide, Qt::KeepAspectRatio,
                                 Qt::SmoothTransformation);
    QBuffer bytes(&out.png);
    bytes.open(QIODevice::WriteOnly);
    picture.convertToFormat(QImage::Format_ARGB32).save(&bytes, "PNG");
    return out;
}
QByteArray checkedCrosshairImage(const QByteArray &png) {
    if (png.isEmpty() || png.size() > 200 * 1024)
        return {};
    QBuffer in;
    in.setData(png);
    in.open(QIODevice::ReadOnly);
    QImageReader reader(&in, "png");
    const auto size = reader.size(); // read from the header, before anything is decoded
    if (size.isEmpty() || size.width() > kCrosshairImageSide || size.height() > kCrosshairImageSide ||
        reader.read().isNull())
        return {};
    return png;
}
} // namespace cf
