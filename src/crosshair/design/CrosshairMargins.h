#pragma once
#include <QImage>
namespace cf {
// Takes away the empty border of a picture, as much on the left as on the right and as much above as below:
// many crosshairs are saved as a whole transparent screen, and what was in the middle has to stay in the
// middle. Null when everything is transparent.
QImage withoutEmptyMargins(const QImage &picture);
} // namespace cf
