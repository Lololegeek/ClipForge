#include "TextLook.h"
#include <algorithm>
#include <array>
namespace cf {
namespace {
std::array<uchar, 256> levelsOf(TextLook::Tone tone) {
    constexpr int kWhite = 180; // darkest channel of a pixel that belongs to white text
    std::array<uchar, 256> levels{};
    for (int v = 0; v < 256; ++v)
        levels[size_t(v)] = uchar(255 - (tone == TextLook::WhiteOnly ? std::clamp((v - kWhite) * 255 / (255 - kWhite), 0, 255) : v));
    return levels;
}
} // namespace
QImage TextLook::apply(const QImage &region) const {
    if (tone == AsIs)
        return region;
    static const auto inverted = levelsOf(Inverted), whiteOnly = levelsOf(WhiteOnly);
    const auto &levels = tone == Inverted ? inverted : whiteOnly;
    QImage out = region.convertToFormat(QImage::Format_RGB32);
    for (int y = 0; y < out.height(); ++y) {
        auto *line = reinterpret_cast<QRgb *>(out.scanLine(y));
        for (int x = 0; x < out.width(); ++x) {
            const int v = levels[size_t(std::min({qRed(line[x]), qGreen(line[x]), qBlue(line[x])}))];
            line[x] = qRgb(v, v, v);
        }
    }
    return out;
}
const QList<TextLook> &textLooks(bool whiteText) {
    static const QList<TextLook> white{{TextLook::WhiteOnly, 3.0}, {TextLook::Inverted, 2.5}, {TextLook::WhiteOnly, 2.0}, {TextLook::AsIs, 2.5}};
    static const QList<TextLook> any{{TextLook::AsIs, 2.5}, {TextLook::AsIs, 2.0}, {TextLook::WhiteOnly, 3.0}, {TextLook::AsIs, 3.0}};
    return whiteText ? white : any;
}
} // namespace cf
