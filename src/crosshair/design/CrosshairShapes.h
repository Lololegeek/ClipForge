#pragma once
#include "CrosshairLayer.h"
#include <QPainterPath>
namespace cf {
// Geometry of a layer around (0, 0), the corner shared by the four pixels in the middle of the screen, before
// its rotation and its offset. An odd width cannot be centred there: it takes the pixel right and below
// instead.
struct CrosshairShape {
    QPainterPath path;
    QPointF centre;      // what the shape turns around
    bool smooth = false; // false: made of whole pixels, drawn without antialiasing
};
CrosshairShape crosshairShape(const CrosshairLayer &layer);
} // namespace cf
