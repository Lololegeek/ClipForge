#pragma once
#include "editor/EditProject.h"
#include <QSize>
#include <QVector>
namespace cf {
struct CaptionSpan {
    double from = 0, to = 0;
    QVector<int> shown; // indexes of the captions on the picture
};
// The texts in the time of the final video: cut, sped up and reordered with the passages. Spans touch each other
// and cover the whole video.
QVector<CaptionSpan> captionSpans(const EditProject &project);
// Draws the texts as transparent pictures in `folder` and returns the FFmpeg concat list that plays them;
// empty if there is nothing to show or the pictures cannot be written.
QString writeCaptionTrack(const EditProject &project, const QSize &frame, const QString &folder);
} // namespace cf
