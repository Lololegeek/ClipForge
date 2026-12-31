#pragma once
#include "CrosshairDesign.h"
#include <optional>
namespace cf {
// A crosshair as one line of text to paste in a chat, and back. The id never travels.
QString crosshairCode(const CrosshairDesign &design);
std::optional<CrosshairDesign> crosshairFromCode(const QString &text);
} // namespace cf
