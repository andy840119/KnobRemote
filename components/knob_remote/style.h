#pragma once

#include <lvgl.h>

#include "esphome/components/knob_ui/theme.h"

// The sizes of the tests. What every screen shares is in knob_ui/theme.h.

namespace esphome::knob_remote::style {

using namespace knob_ui::style;

// Test screens
static constexpr int BAR_W = 36;         ///< of the bars that move over the screen

static constexpr uint32_t ROTATE_CLOSE_MS = 2000;  ///< a full-screen UI that the knob opened closes this long after it

}  // namespace esphome::knob_remote::style
