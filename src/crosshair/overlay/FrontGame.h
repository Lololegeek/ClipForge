#pragma once
#include "../CrosshairChoice.h"
namespace cf {
// The window in front, from what Windows says of it. `game` is left to the caller. Empty for ClipForge
// itself.
FrontWindow frontWindow();
QPoint mainScreenCentre(); // real pixels
} // namespace cf
