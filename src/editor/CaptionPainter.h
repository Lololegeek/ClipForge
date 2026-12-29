#pragma once
#include "EditProject.h"
#include <QPainter>
namespace cf {
// Draws a text of the montage inside `frame`. The export and the preview share it, so they look the same.
// Returns the area covered.
QRectF paintCaption(QPainter &painter, const QRectF &frame, const Caption &caption);
} // namespace cf
