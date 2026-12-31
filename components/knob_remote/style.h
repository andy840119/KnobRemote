#pragma once

#include <lvgl.h>

#include "esphome/components/knob_ui/theme.h"

// The sizes of the tests. What every screen shares is in knob_ui/theme.h.

namespace esphome::knob_remote::style {

using namespace knob_ui::style;

// Test screens
static constexpr int BAR_W = 36;         ///< of the bars that move over the screen

}  // namespace esphome::knob_remote::style
