#pragma once
// Draws every Pocket OS screen into the gfx frame buffer.
#include <stdint.h>

namespace ui {

void begin();
// Renders one frame for time 'now' (ms). Returns false when the screen is off
// and nothing needs drawing.
bool render(uint32_t now);
// True while something on screen is moving, so the caller should draw at the
// full frame rate; otherwise a few frames a second are enough.
bool wantsFast(uint32_t now);

}  // namespace ui
