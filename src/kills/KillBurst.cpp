#include "KillBurst.h"
#include <algorithm>
namespace cf {
void KillBurst::add(qint64 at) {
    kills_ << at;
    std::sort(kills_.begin(), kills_.end());
}
std::optional<KillBurst::Clip> KillBurst::take(qint64 now) {
    if (kills_.isEmpty())
        return {};
    const qint64 quiet = kills_.last() + (rules_.after + rules_.lag) * 1000LL;
    const qint64 full = kills_.first() + std::max(1, rules_.longest - rules_.before) * 1000LL;
    if (now < std::min(quiet, full))
        return {};
    const Clip clip{double(now - kills_.first()) / 1000.0 + rules_.before, int(kills_.size())};
    kills_.clear();
    if (clip.kills < rules_.minimum)
        return {};
    return clip;
}
} // namespace cf
