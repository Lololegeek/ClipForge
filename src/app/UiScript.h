#pragma once
#include <QString>
class QQuickWindow;
namespace cf {
// Plays a file of interface actions on the window (--ui-script), one per line: "<delay ms> <command> <arguments>".
//   key Ctrl+K · type text · click x y · double x y · move x y · drag x1 y1 x2 y2 · wheel x y delta
//   eval <JavaScript in App.qml> (result logged) · shot <name> (saved in the data directory) · quit
// Returns false when the file cannot be read.
bool playUiScript(QQuickWindow *window, const QString &file, const QString &shots);
} // namespace cf
