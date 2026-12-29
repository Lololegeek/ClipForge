#include "KillFocus.h"
#include <algorithm>
#include <cmath>
namespace cf {
namespace {
constexpr double kShortest = 0.3; // no passage shorter than this is left behind (cuts.js: MIN)
constexpr double kTouch = 0.02;   // two passages this close follow each other in the source
int segmentAt(const EditProject &p, double at) {
    for (int i = 0; i < p.segments.size(); ++i)
        if (at >= p.segments[i].in - 0.001 && at <= p.segments[i].out + 0.001)
            return i;
    return -1;
}
bool plain(const Segment &s) {
    return s.speed == 1 && s.zoom == 1;
}
} // namespace

int focusedSegment(const EditProject &p, double at) {
    for (int i = 0; i < p.segments.size(); ++i) {
        const auto &s = p.segments[i];
        if (at >= s.in - 0.001 && at <= s.out + 0.001 && s.zoom > 1 && s.speed < 1)
            return i;
    }
    return -1;
}
bool addKillFocus(EditProject &p, double at, const KillFocus &focus) {
    const int i = segmentAt(p, at);
    if (i < 0 || focusedSegment(p, at) >= 0 || p.segments.size() > 126)
        return false;
    const Segment whole = p.segments[i];
    double from = at - focus.before, to = at + focus.after;
    if (from - whole.in < kShortest)
        from = whole.in;
    if (whole.out - to < kShortest)
        to = whole.out;
    Segment slow = whole;
    slow.in = from;
    slow.out = to;
    slow.speed = focus.speed;
    slow.zoom = focus.zoom;
    p.segments[i] = slow;
    if (to < whole.out) {
        Segment rest = whole;
        rest.in = to;
        p.segments.insert(i + 1, rest);
    }
    if (from > whole.in) {
        Segment lead = whole;
        lead.out = from;
        p.segments.insert(i, lead);
    }
    return true;
}
bool removeKillFocus(EditProject &p, double at) {
    int i = focusedSegment(p, at);
    if (i < 0)
        return false;
    p.segments[i].speed = p.segments[i].zoom = 1;
    if (i + 1 < p.segments.size() && plain(p.segments[i + 1]) && std::abs(p.segments[i + 1].in - p.segments[i].out) < kTouch) {
        p.segments[i].out = p.segments[i + 1].out;
        p.segments.remove(i + 1);
    }
    if (i > 0 && plain(p.segments[i - 1]) && std::abs(p.segments[i].in - p.segments[i - 1].out) < kTouch) {
        p.segments[i - 1].out = p.segments[i].out;
        p.segments.remove(i);
    }
    return true;
}
} // namespace cf
