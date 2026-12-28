#include "PlayerName.h"
#include <QList>
#include <algorithm>
namespace cf {
QStringList playerNames(const QString &setting) {
    QStringList names;
    for (const auto &part : setting.split(',', Qt::SkipEmptyParts)) {
        const QString name = part.section('#', 0, 0).trimmed(); // "Name#TAG" is shown as "Name" in game
        if (foldName(name).size() >= 2 && !names.contains(name))
            names << name;
    }
    return names;
}
QString foldName(const QString &text) {
    QString out;
    for (QChar c : text.normalized(QString::NormalizationForm_KD)) {
        if (c == '|')
            c = 'l';
        if (!c.isLetterOrNumber())
            continue;
        c = c.toLower();
        switch (c.unicode()) {
        case '0': c = 'o'; break;
        case '1':
        case 'i': c = 'l'; break;
        case '5': c = 's'; break;
        case '8': c = 'b'; break;
        default: break;
        }
        out += c;
    }
    return out;
}
int editDistance(const QString &a, const QString &b) {
    QList<int> row(b.size() + 1);
    for (int j = 0; j <= b.size(); ++j)
        row[j] = j;
    for (int i = 1; i <= a.size(); ++i) {
        int diagonal = row[0];
        row[0] = i;
        for (int j = 1; j <= b.size(); ++j) {
            const int above = row[j];
            row[j] = std::min({above + 1, row[j - 1] + 1, diagonal + (a[i - 1] == b[j - 1] ? 0 : 1)});
            diagonal = above;
        }
    }
    return row[b.size()];
}
bool isPlayer(const QString &text, const QStringList &names, bool allowTag) {
    const QString read = foldName(text);
    if (read.size() < 2)
        return false;
    for (const auto &entry : names) {
        const QString name = foldName(entry);
        const int allowed = name.size() >= 9 ? 2 : name.size() >= 5 ? 1 : 0;
        if (editDistance(read, name) <= allowed || (allowTag && name.size() >= 4 && read.endsWith(name)))
            return true;
    }
    return false;
}
} // namespace cf
