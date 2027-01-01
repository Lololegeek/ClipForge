#pragma once
#include "crosshair/overlay/CrosshairOverlay.h"
namespace cf {
class Controller;
// Whether the window in front is a game, with the same rules as the Games page. The controller must outlive
// it.
CrosshairOverlay::GameTest crosshairGameTest(const Controller &controller);
} // namespace cf
