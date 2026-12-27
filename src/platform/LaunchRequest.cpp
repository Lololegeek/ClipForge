#include "LaunchRequest.h"
#include <QFileInfo>
namespace cf {
namespace {
QString absolute(const QString &path) {
    return path.isEmpty() ? QString() : QFileInfo(path).absoluteFilePath();
}
} // namespace
LaunchRequest parseLaunch(const QStringList &args) {
    static const QStringList withValue{"--data-dir", "--obs-runtime", "--ui-script"};
    LaunchRequest r;
    for (int i = 1; i < args.size(); ++i) {
        const QString &a = args[i];
        if (withValue.contains(a)) {
            ++i;
        } else if (a == "--export-mp4") {
            if (i + 1 < args.size())
                r = {LaunchRequest::ExportMp4, absolute(args[++i])};
        } else if (!a.startsWith("--") && r.action == LaunchRequest::None && !a.trimmed().isEmpty()) {
            r = {LaunchRequest::Open, absolute(a)};
        }
    }
    return r;
}
QByteArray encodeLaunch(const LaunchRequest &request) {
    switch (request.action) {
    case LaunchRequest::Open:
        return "open\t" + request.path.toUtf8() + "\n";
    case LaunchRequest::ExportMp4:
        return "export-mp4\t" + request.path.toUtf8() + "\n";
    default:
        return "show\n";
    }
}
LaunchRequest decodeLaunch(const QByteArray &line) {
    const QByteArray text = line.trimmed();
    const int tab = text.indexOf('\t');
    const QByteArray verb = tab < 0 ? text : text.left(tab);
    const QString path = tab < 0 ? QString() : QString::fromUtf8(text.mid(tab + 1));
    if (verb == "open" && !path.isEmpty())
        return {LaunchRequest::Open, path};
    if (verb == "export-mp4" && !path.isEmpty())
        return {LaunchRequest::ExportMp4, path};
    return {LaunchRequest::Show, {}};
}
} // namespace cf
