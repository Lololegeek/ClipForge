#pragma once
#include <QByteArray>
#include <QString>
#include <QStringList>
namespace cf {
// What Windows Explorer asks of ClipForge: a double-click on a clip opens it in the editor, the
// "Exporter en MP4" entry of its right-click menu exports it. A second ClipForge.exe forwards the
// request to the running instance over its local socket, one line per request.
struct LaunchRequest {
    enum Action { None, Show, Open, ExportMp4 };
    Action action = None;
    QString path;
    bool operator==(const LaunchRequest &o) const {
        return action == o.action && path == o.path;
    }
};
// args as QCoreApplication::arguments() gives them (program first). "ClipForge.exe <clip>" opens the clip,
// "ClipForge.exe --export-mp4 <clip>" exports it. The values of --data-dir and --obs-runtime are not clips.
LaunchRequest parseLaunch(const QStringList &args);
// One line for the instance socket ("open\t<path>\n"); decodeLaunch reads it back. A bare "show", sent
// by ClipForge 1.2 and older, still brings the window up.
QByteArray encodeLaunch(const LaunchRequest &request);
LaunchRequest decodeLaunch(const QByteArray &line);
} // namespace cf
