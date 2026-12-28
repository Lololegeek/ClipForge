#pragma once
#include <obs.h>
namespace cf {
// HDR capture -> SDR clip. OBS compresses the whole picture (white becomes grey), and capturing in SDR burns
// everything brighter than 80 nits. A game drawn in SDR must come out as it was drawn: this filter keeps every
// colour up to SDR white and only cuts the highlights above it. It does nothing on an SDR screen.
void registerSdrPicture();             // once, after obs_startup()
void keepSdrPicture(obs_source_t *source);
} // namespace cf
