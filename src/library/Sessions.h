#pragma once
#include <QVariantList>
namespace cf {
// Groups clips (newest first) into play sessions: same game, and at most gapMinutes between two clips.
// Each session is {game, start, end, bytes, unsorted, clips}; start and end are ISO dates.
QVariantList groupSessions(const QVariantList &clips, int gapMinutes = 60);
} // namespace cf
