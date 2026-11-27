// sa2-nx (2026-10-20): the game's frame pacing with Renut's renderer (sa2_renut_pacing.cpp).
#pragma once

#include <cstdint>

namespace sa2::renut {

struct PacingMetrics {
  float fps = 0.0f;
  float avg_frame_ms = 0.0f;
  float max_frame_ms = 0.0f;
  uint64_t hitches_over_45ms = 0;
};

// Called by the Swap hook before the frame goes to the render thread: waits until the game's presentation interval
// since the previous Swap has passed (the console's vertical blank).
void PaceSwap(uint32_t device_va);

// Freeze or resume the game thread cooperatively at swap boundaries while the quick menu is open.
void SetMenuPaused(bool paused);

// Lightweight snapshot for the L3+R3 performance overlay.
PacingMetrics GetPacingMetrics();

}  // namespace sa2::renut
