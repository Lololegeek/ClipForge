#include "Sessions.h"
#include <QDateTime>
#include <QVariantMap>
#include <cmath>
namespace cf {
QVariantList groupSessions(const QVariantList &clips, int gapMinutes) {
    QVariantList out;
    QVariantList group;
    QString game;
    QDateTime oldest;
    qint64 bytes = 0;
    int unsorted = 0;
    auto flush = [&] {
        if (group.isEmpty())
            return;
        out << QVariantMap{{"game", game},
                           {"start", group.last().toMap()["created"]},
                           {"end", group.first().toMap()["created"]},
                           {"bytes", bytes},
                           {"unsorted", unsorted},
                           {"clips", group}};
        group.clear();
        bytes = 0;
        unsorted = 0;
    };
    for (const auto &entry : clips) {
        const auto clip = entry.toMap();
        const auto at = QDateTime::fromString(clip["created"].toString(), Qt::ISODateWithMs);
        const QString name = clip["game"].toString();
        const bool far = !at.isValid() || !oldest.isValid() || std::llabs(at.secsTo(oldest)) > gapMinutes * 60LL;
        if (group.isEmpty() || name != game || far)
            flush();
        game = name;
        oldest = at;
        bytes += clip["size"].toLongLong();
        unsorted += clip["sorted"].toInt() == 0;
        group << clip;
    }
    flush();
    return out;
}
} // namespace cf
