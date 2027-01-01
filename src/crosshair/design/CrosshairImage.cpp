#include "CrosshairImage.h"
#include <QBuffer>
#include <QImageReader>
namespace cf {
QByteArray importCrosshairImage(const QString &file, QString *error) {
    QImageReader reader(file);
    reader.setAutoTransform(true);
    QImage picture = reader.read();
    if (picture.isNull()) {
        if (error)
            *error = "Image illisible : essaie un fichier PNG ou JPG.";
        return {};
    }
    if (picture.width() > kCrosshairImageSide || picture.height() > kCrosshairImageSide)
        picture = picture.scaled(kCrosshairImageSide, kCrosshairImageSide, Qt::KeepAspectRatio,
                                 Qt::SmoothTransformation);
    QByteArray png;
    QBuffer out(&png);
    out.open(QIODevice::WriteOnly);
    picture.convertToFormat(QImage::Format_ARGB32).save(&out, "PNG");
    return png;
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
