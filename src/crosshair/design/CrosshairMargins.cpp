#include "CrosshairMargins.h"
#include <algorithm>
namespace cf {
QImage withoutEmptyMargins(const QImage &source) {
    if (!source.hasAlphaChannel())
        return source;
    const QImage picture = source.convertToFormat(QImage::Format_ARGB32);
    const int w = picture.width(), h = picture.height();
    int across = w, down = h; // empty columns and rows, on the side that has the fewest
    for (int y = 0; y < h; ++y) {
        const auto *line = reinterpret_cast<const QRgb *>(picture.constScanLine(y));
        const auto seen = [](QRgb c) { return qAlpha(c) > 0; };
        const auto *first = std::find_if(line, line + w, seen);
        if (first == line + w)
            continue;
        const auto *last = line + w - 1;
        while (!seen(*last))
            --last;
        across = std::min({across, int(first - line), int(line + w - 1 - last)});
        down = std::min({down, y, h - 1 - y});
    }
    if (down == h)
        return {};
    return picture.copy(across, down, w - 2 * across, h - 2 * down);
}
} // namespace cf
