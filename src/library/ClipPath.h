#pragma once
#include <QString>
namespace cf {
// The same text for every way Windows writes a path: "C:\Users\LOÉVAN\a.mp4" and "C:/Users/Loévan/a.mp4".
// SQLite cannot do it: its NOCASE only knows ASCII, and a user folder may well have an accent.
QString clipPathKey(const QString &path);
bool sameClipPath(const QString &a, const QString &b);
} // namespace cf
