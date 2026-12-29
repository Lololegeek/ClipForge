#pragma once
#include <QVariantList>
namespace cf {
struct BestOfRules {
    double before = 4, after = 2;  // seconds kept around the kills
    double gap = 6;                // kills closer than this are one moment
    double longest = 60;           // length aimed for, in seconds
};
// "Double kill" for 2 kills, and so on.
QString killSeriesName(int kills);
// The best moments of a list of clips (rows of the library), in the order they were played. Each one is
// {path, from, duration, kills, game, title, subtitle}, ready for SlideshowExport. A kill saved in two clips
// counts once.
QVariantList bestMoments(const QVariantList &clips, const BestOfRules &rules = {});
} // namespace cf
