#pragma once
#include <QImage>
#include <QList>
namespace cf {
// Text recognition misses about one line in four, never the same ones when the picture is prepared differently.
// A line of a kill feed stays for several scans, so each scan uses the next look instead of doing them all.
struct TextLook {
    enum Tone {
        AsIs,
        Inverted,  // darkest channel, inverted: white text on any coloured strip becomes dark on light
        WhiteOnly, // the same, with everything that is not nearly white removed
    };
    Tone tone;
    double scale; // for a region as high as on a 1080p screen
    QImage apply(const QImage &region) const;
};
// whiteText: the names are written in white, whatever the team.
const QList<TextLook> &textLooks(bool whiteText);
} // namespace cf
