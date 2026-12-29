#include "ClipInput.h"
#include "archive/ClipArchive.h"
namespace cf {
QStringList withInput(QStringList args, const QString &path, bool probe) {
    const qsizetype at = args.indexOf(path);
    QStringList in = archive::inputArguments(path);
    if (at < 0 || in.isEmpty())
        return args;
    if (probe)
        in.removeAll("-i"); // ffprobe takes the file without -i
    const qsizetype from = at > 0 && args[at - 1] == "-i" ? at - 1 : at;
    args.remove(from, at - from + 1);
    for (qsizetype i = 0; i < in.size(); ++i)
        args.insert(from + i, in[i]);
    return args;
}
} // namespace cf
