#pragma once
#include <QString>
namespace cf {
// .cfclip in Windows Explorer, for the current user only (no administrator rights): ClipForge's icon,
// a double-click opens the clip in ClipForge, and the right-click menu gets "Ouvrir avec ClipForge" and
// "Exporter en MP4 avec ClipForge". The installer writes the same keys and removes them on uninstall;
// the app writes them again at launch because an in-app (delta) update never runs the installer.
namespace association {
inline constexpr char kProgId[] = "ClipForge.cfclip";
inline constexpr char kClasses[] = "Software\\Classes";
// True when every key already points to exe. classesKey is relative to HKEY_CURRENT_USER (tests use their
// own key so they never touch the real association).
bool isRegistered(const QString &exe, const QString &classesKey = kClasses);
// Writes the keys that differ and tells Explorer when something changed. Returns false on a registry error.
bool registerCfclip(const QString &exe, const QString &classesKey = kClasses);
// The value of the default verb's command, e.g. "C:\...\ClipForge.exe" "%1".
QString openCommand(const QString &exe);
QString exportCommand(const QString &exe);
} // namespace association
} // namespace cf
