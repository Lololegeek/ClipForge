#pragma once
#include "CrosshairDesign.h"
#include <QImage>
namespace cf {
// The crosshair as shown over a game: one pixel of the picture is one pixel of the screen, transparent
// around, and the middle of the screen is the middle of the picture (its size is always even). Null when
// there is nothing to draw.
QImage paintCrosshair(const CrosshairDesign &design);
} // namespace cf
