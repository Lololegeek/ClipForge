#pragma once
#include <QString>
#include <QStringList>
namespace cf {
// The names typed by the user ("Pseudo1, Pseudo2").
QStringList playerNames(const QString &setting);
// Letters and digits only, without case, accents, or the difference between characters that a text reader
// confuses (0 and o, 1 and l...).
QString foldName(const QString &text);
// Number of letters to change to go from one to the other.
int editDistance(const QString &a, const QString &b);
// True when a piece of read text is one of these names, with a clan tag in front or a letter misread.
bool isPlayer(const QString &text, const QStringList &names, bool allowTag = true);
} // namespace cf
