#pragma once

#include <cmath>

#include "theme.h"

// How a screen follows a finger, see spec/device/animation.md. The parts that can do it have grab() for the start,
// drag() with the way since then, and release() to go back. To finish, show the next one instead, which goes on from
// where it is.

namespace esphome::knob_ui {

/// Does the screen change when the finger leaves? `moved` and `size`, the way to the next one, are design px, and
/// `speed` is px/ms. A finger that still moves decides with its direction, one that rested with how far it came.
inline bool drag_goes(float moved, float size, float speed) {
  if (std::fabs(speed) >= style::DRAG_FLICK)
    return speed * moved > 0;
  return std::fabs(moved) >= size / 2;
}

/// Which one is in the middle, as a fraction, after a drag of `items` from `from`. Only one further than `current`, and
/// slower past the end.
inline float drag_position(float from, float items, int current, int count) {
  const float at = std::fmin(std::fmax(from + items, current - 1), current + 1), last = count - 1;
  return at < 0 ? at * style::DRAG_LIMIT : at > last ? last + (at - last) * style::DRAG_LIMIT : at;
}

}  // namespace esphome::knob_ui
