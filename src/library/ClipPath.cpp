#include "ClipPath.h"
#include <QDir>
namespace cf {
QString clipPathKey(const QString &path) {
    // Lower case, not upper: "ß" would become "SS" and join two different files.
    return QDir::fromNativeSeparators(path).toLower();
}
bool sameClipPath(const QString &a, const QString &b) {
    return clipPathKey(a) == clipPathKey(b);
}
} // namespace cf
