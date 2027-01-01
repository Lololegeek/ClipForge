#pragma once
#include <QByteArray>
#include <QString>
namespace cf {
// Pictures live inside the crosshair as small PNG files: one crosshair, one share code, nothing to lose on
// the disk.
constexpr int kCrosshairImageSide = 128; // pixels kept
constexpr int kCrosshairLargest = 200;   // size of a shape on the screen
struct CrosshairPicture {
    QByteArray png; // empty: the file cannot be used
    int size = 0;   // width on the screen: the one in the file, kCrosshairLargest at most
};
// Reads any picture, transparency included, without its empty margins. A big one is shrunk.
CrosshairPicture importCrosshairImage(const QString &file, QString *error);
// The same bytes when they are a PNG of an accepted size, nothing otherwise (share codes come from anyone).
QByteArray checkedCrosshairImage(const QByteArray &png);
} // namespace cf
