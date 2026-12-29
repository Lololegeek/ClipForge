#include "BestOf.h"
#include <QDateTime>
#include <QVariantMap>
#include <QVector>
#include <algorithm>
#include <cmath>
namespace cf {
namespace {
struct Moment {
    QVariantMap clip;
    double first, last; // seconds of the clip
    qint64 at;          // epoch ms of the first kill
    int kills;
    double length = 0, from = 0;
};
// The file is written when the replay is saved: its date is the end of the clip.
qint64 startOf(const QVariantMap &clip) {
    const auto end = QDateTime::fromString(clip["created"].toString(), Qt::ISODateWithMs);
    return end.isValid() ? end.toMSecsSinceEpoch() - qint64(clip["duration"].toDouble() * 1000) : 0;
}
} // namespace

QString killSeriesName(int kills) {
    static const QStringList names{"Kill", "Double kill", "Triple kill", "Quadruple kill", "Ace"};
    return kills <= 5 ? names[std::max(1, kills) - 1] : QString("%1 kills d'affilée").arg(kills);
}
QVariantList bestMoments(const QVariantList &clips, const BestOfRules &rules) {
    QVector<QVariantMap> rows;
    for (const auto &c : clips)
        rows << c.toMap();
    std::stable_sort(rows.begin(), rows.end(), [](const auto &a, const auto &b) { return startOf(a) < startOf(b); });
    QVector<Moment> moments;
    QVector<QPair<QString, qint64>> seen;
    for (const auto &clip : rows) {
        if (clip["missing"].toBool())
            continue;
        const qint64 start = startOf(clip);
        const QString game = clip["game"].toString();
        QVector<double> kills;
        for (const auto &k : clip["kills"].toList())
            kills << k.toDouble();
        std::sort(kills.begin(), kills.end());
        bool open = false;
        for (double k : kills) {
            const qint64 at = start + qint64(k * 1000);
            const bool known = start && std::any_of(seen.begin(), seen.end(), [&](const auto &s) {
                return s.first == game && std::llabs(s.second - at) < 1500;
            });
            if (known) {
                open = false;
                continue;
            }
            seen << qMakePair(game, at);
            if (open && k - moments.last().last <= rules.gap) {
                moments.last().last = k;
                ++moments.last().kills;
            } else {
                moments << Moment{clip, k, k, at, 1};
                open = true;
            }
        }
    }
    for (auto &m : moments) {
        m.from = std::max(0.0, m.first - rules.before);
        m.length = std::min(m.clip["duration"].toDouble(), m.last + rules.after) - m.from;
    }
    moments.removeIf([](const Moment &m) { return m.length < 0.5; });
    // Longest series first, then favourites, then the fastest ones.
    auto order = moments;
    std::stable_sort(order.begin(), order.end(), [](const Moment &a, const Moment &b) {
        const int fa = a.clip["favorite"].toInt(), fb = b.clip["favorite"].toInt();
        return a.kills != b.kills ? a.kills > b.kills : fa != fb ? fa > fb : a.length < b.length;
    });
    QVector<Moment> kept;
    double total = 0;
    for (const auto &m : order)
        if (kept.isEmpty() || total + m.length <= rules.longest) {
            kept << m;
            total += m.length;
        }
    std::stable_sort(kept.begin(), kept.end(), [](const Moment &a, const Moment &b) { return a.at < b.at; });
    QVariantList out;
    for (const auto &m : kept)
        out << QVariantMap{{"path", m.clip["path"]},
                           {"from", m.from},
                           {"duration", m.length},
                           {"kills", m.kills},
                           {"game", m.clip["game"]},
                           {"title", killSeriesName(m.kills)},
                           {"subtitle", m.clip["game"]}};
    return out;
}
} // namespace cf
