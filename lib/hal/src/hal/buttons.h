#pragma once

// What the interrupt of a button records (see hal/trmnl_buttons.h); the
// evaluation is core::ButtonLogic.

#include <cstdint>

namespace hal {

// Edges closer than this belong to the bouncing of the contacts.
inline constexpr int64_t kButtonEdgeStableMs = 30;

struct ButtonSample {
  bool press_latched = false;  // a press since the last sample
  int64_t press_at_ms = 0;     // time of that press
  bool pressed_now = false;    // current level of the pin (pressed = true)
  int64_t last_edge_ms = 0;    // time of the last edge (press or release)
};

// What the interrupt of one button keeps between edges.
struct EdgeState {
  bool down = false;       // a press started and is not over yet
  bool last_read = false;  // level read at the last edge
  int64_t last_edge_ms = -1000000;
  int64_t burst_start_ms = 0;  // first edge after a quiet line
};

// The interrupt at an edge; pressed is the level it reads, which may be
// wrong while the contacts bounce. True if a press starts (at
// state.burst_start_ms).
//
// Edges come in bursts. The level read at the last edge of a burst is
// right (nothing flips after it), so it tells at the next burst whether a
// press is down. Within a burst the first edge that reads "pressed" while
// none is down starts a press, dated to the start of the burst:
// - it counts even if the first edge read "released" (G7: the correct
//   second edge came too soon and was dropped);
// - an edge reading "pressed" in the burst of a release never counts
//   (25.10.2026: the first bouncing edge of the release after a long hold of
//   KEY3 read "pressed" and counted as a new press).
inline bool onButtonEdge(EdgeState& state, bool pressed, int64_t now_ms) {
  if (now_ms - state.last_edge_ms >= kButtonEdgeStableMs) {
    state.burst_start_ms = now_ms;
    state.down = state.last_read;
  }
  state.last_edge_ms = now_ms;
  state.last_read = pressed;
  if (!pressed || state.down) return false;
  state.down = true;
  return true;
}

}  // namespace hal
