#pragma once
#include <QByteArray>
#include <QImage>
#include <QVector>
namespace cf {
// QR code of a short text (106 bytes at most), medium error correction, versions 1 to 6. One entry per module,
// row by row, without the quiet zone; empty when the text is too long.
struct QrCode {
    int size = 0;
    QVector<bool> dark;
    static QrCode encode(const QByteArray &text);
    // Black on white, with the quiet zone of 4 modules, `scale` pixels per module.
    QImage image(int scale) const;
};
} // namespace cf
