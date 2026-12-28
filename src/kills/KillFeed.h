#pragma once
#include <QList>
#include <QRectF>
#include <QString>
#include <QStringList>
#include <optional>
namespace cf {
struct TextWord {
    QString text;
    QRectF box;
};
// Finds the player's own kills in the words read on screen, scan after scan. A line stays several seconds: it
// counts once, and only when two scans agree, which removes most misreadings.
class KillFeed {
  public:
    void setNames(const QStringList &names) {
        names_ = names;
    }
    void clear() {
        seen_.clear();
    }
    // The player has just killed: a line is waiting for its second look, or others may follow.
    bool lively() const {
        return !seen_.isEmpty();
    }
    // Times of the kills confirmed by this scan (when they were first seen).
    QList<qint64> read(const QList<QList<TextWord>> &feeds, const QList<TextWord> &banner, qint64 at);
    // Words on the same line, left to right.
    static QList<QStringList> lines(QList<TextWord> words);
    // Who the player killed according to one line, or nothing.
    static std::optional<QString> victimInFeed(const QStringList &line, const QStringList &names);
    static std::optional<QString> victimInBanner(const QStringList &line);

  private:
    struct Entry {
        QString victim;
        qint64 first, last;
        int scans;
    };
    QStringList names_;
    QList<Entry> seen_;
};
} // namespace cf
