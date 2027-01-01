#pragma once
#include "CrosshairDesign.h"
namespace cf {
// Ready-made crosshairs, all drawn for ClipForge. Their ids start with "std-" and never change: settings
// refer to them.
const QVector<CrosshairDesign> &crosshairPresets();
bool isCrosshairPreset(const QString &id);
} // namespace cf
