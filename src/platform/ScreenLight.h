#pragma once
#include <QString>
namespace cf {
// Brightness of SDR white on an HDR monitor, in nits (the "SDR content brightness" setting of Windows).
// monitor: device path as OBS gives it; empty for the primary screen. 0 when unknown or when HDR is off.
float sdrWhiteNits(const QString &monitor);
// The same, for the monitor where the main window of a program (file name of its executable) is.
float sdrWhiteNitsOf(const QString &executable);
} // namespace cf
