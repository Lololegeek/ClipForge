#pragma once
#include "EditProject.h"
namespace cf {
// Slow motion with a punch-in around one moment of the montage.
struct KillFocus {
    double before = 0.6, after = 0.9; // seconds of the source around the moment
    double speed = 0.5, zoom = 1.5;
};
// The passage around `at` that already has the effect; -1 if there is none.
int focusedSegment(const EditProject &project, double at);
// Cuts the passage that holds `at` in three and slows the middle one down. False when `at` is not in the
// montage, already has the effect, or there is no room for more passages.
bool addKillFocus(EditProject &project, double at, const KillFocus &focus = {});
// Puts the passage back to normal and joins it to its neighbours again.
bool removeKillFocus(EditProject &project, double at);
} // namespace cf
