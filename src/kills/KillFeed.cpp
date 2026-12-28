#include "KillFeed.h"
#include "PlayerName.h"
#include <QSet>
#include <algorithm>
namespace cf {
namespace {
constexpr qint64 kForget = 8000; // ms without seeing a line before the same victim counts again
constexpr int kScans = 2;

// The lists hold words as foldName() gives them.
QSet<QString> folded(std::initializer_list<const char *> words) {
    QSet<QString> set;
    for (const auto *w : words)
        set.insert(foldName(QString::fromUtf8(w)));
    return set;
}
bool isPassive(const QString &w) {
    static const auto set = folded({"by", "par"});
    return set.contains(w);
}
bool isVerb(const QString &w) {
    static const auto set = folded({"eliminated", "elimination", "éliminé", "éliminée", "killed", "tué", "tuée", "knocked", "downed",
                                    "abattu", "assommé", "out", "down", "has", "a", "été", "was", "been", "à", "terre", "mis", "met"});
    return set.contains(w);
}
bool isMeans(const QString &w) { // what follows is the weapon
    static const auto set = folded({"with", "avec", "using"});
    return set.contains(w);
}
// The name in the middle of verbs, weapons and distances. Empty when no real name is left.
QString victimOf(const QStringList &words) {
    QString victim;
    for (const auto &word : words) {
        const QString w = foldName(word);
        if (isMeans(w) && !victim.isEmpty())
            break;
        if (w.size() >= 2 && !isVerb(w) && std::any_of(word.cbegin(), word.cend(), [](QChar c) { return c.isLetter(); }))
            victim += w;
    }
    return victim.size() >= 3 ? victim : QString();
}
bool sameVictim(const QString &a, const QString &b) {
    return a.contains(b) || b.contains(a) || editDistance(a, b) * 10 <= 3 * std::max(a.size(), b.size());
}
} // namespace

QList<QStringList> KillFeed::lines(QList<TextWord> words) {
    std::sort(words.begin(), words.end(), [](const TextWord &a, const TextWord &b) { return a.box.center().y() < b.box.center().y(); });
    QList<QList<TextWord>> rows;
    for (const auto &w : words) {
        if (!rows.isEmpty()) {
            const auto &last = rows.last().last().box;
            if (w.box.center().y() - last.center().y() < 0.5 * std::max(w.box.height(), last.height())) {
                rows.last() << w;
                continue;
            }
        }
        rows << QList<TextWord>{w};
    }
    QList<QStringList> out;
    for (auto &row : rows) {
        std::sort(row.begin(), row.end(), [](const TextWord &a, const TextWord &b) { return a.box.x() < b.box.x(); });
        QStringList line;
        for (const auto &w : row)
            line << w.text;
        out << line;
    }
    return out;
}
std::optional<QString> KillFeed::victimInFeed(const QStringList &line, const QStringList &names) {
    // The player's name may be read as several words; a clan tag is only looked for in front of a single one,
    // or "by Name" would be taken for the whole name.
    for (int count = 1; count <= std::min<int>(3, int(line.size())); ++count)
        for (int from = 0; from + count <= line.size(); ++from) {
            if (!isPlayer(line.mid(from, count).join(QString()), names, count == 1))
                continue;
            const auto before = line.mid(0, from), after = line.mid(from + count);
            QString victim;
            if (!before.isEmpty() && isPassive(foldName(before.last()))) { // "X was eliminated by me"
                victim = victimOf(before.mid(0, before.size() - 1));
            } else {
                const bool chat = line[from + count - 1].endsWith(':') || (!after.isEmpty() && after.first().startsWith(':'));
                const bool killed = std::any_of(after.cbegin(), after.cend(), [](const QString &w) { return isPassive(foldName(w)); });
                if (chat || killed)
                    return {};
                victim = victimOf(after);
            }
            if (victim.isEmpty() || isPlayer(victim, names))
                return {};
            return victim;
        }
    return {};
}
std::optional<QString> KillFeed::victimInBanner(const QStringList &line) {
    static const auto kills = folded({"eliminated", "éliminé", "éliminée", "elimination", "killed", "tué", "knocked"});
    static const auto me = folded({"you", "have", "vous", "avez", "tu", "as"});
    for (int i = 0; i < line.size(); ++i) {
        const QString w = foldName(line[i]);
        if (me.contains(w))
            continue;
        if (!kills.contains(w)) // somebody else's kill, or another message
            return {};
        const auto after = line.mid(i + 1);
        if (std::any_of(after.cbegin(), after.cend(), [](const QString &x) { return isPassive(foldName(x)); }))
            return {};
        const QString victim = victimOf(after);
        return victim.isEmpty() ? std::nullopt : std::optional(victim);
    }
    return {};
}
QList<qint64> KillFeed::read(const QList<QList<TextWord>> &feeds, const QList<TextWord> &banner, qint64 at) {
    seen_.removeIf([&](const Entry &e) { return at - e.last > kForget; });
    QStringList victims; // of this scan: the feed and the banner announce the same kill
    auto add = [&](const std::optional<QString> &victim) {
        if (victim && std::none_of(victims.cbegin(), victims.cend(), [&](const QString &v) { return sameVictim(v, *victim); }))
            victims << *victim;
    };
    if (!names_.isEmpty())
        for (const auto &feed : feeds)
            for (const auto &line : lines(feed))
                add(victimInFeed(line, names_));
    for (const auto &line : lines(banner))
        add(victimInBanner(line));
    QList<qint64> kills;
    for (const auto &victim : victims) {
        const auto it = std::find_if(seen_.begin(), seen_.end(), [&](const Entry &e) { return sameVictim(e.victim, victim); });
        if (it == seen_.end()) {
            seen_ << Entry{victim, at, at, 1};
            continue;
        }
        it->last = at;
        if (++it->scans == kScans)
            kills << it->first;
    }
    return kills;
}
} // namespace cf
