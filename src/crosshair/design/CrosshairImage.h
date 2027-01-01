#pragma once
#include <QByteArray>
#include <QString>
namespace cf {
// Pictures live inside the crosshair as small PNG files: one crosshair, one share code, nothing to lose on
// the disk.
constexpr int kCrosshairImageSide = 128;
// Reads any picture and shrinks it. Empty and an error when the file cannot be used.
QByteArray importCrosshairImage(const QString &file, QString *error);
// The same bytes when they are a PNG of an accepted size, nothing otherwise (share codes come from anyone).
QByteArray checkedCrosshairImage(const QByteArray &png);
} // namespace cf
