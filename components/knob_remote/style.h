#pragma once

#include <lvgl.h>

// The look of the device: colours, sizes and texts, taken from design/device/constants/README.md.
// Sizes are px on the 360 x 360 design canvas, see spec/device/canvas.md. Angles start at the top, clockwise.

namespace esphome::knob_remote::style {

static constexpr int CANVAS = 360;
static constexpr int C = CANVAS / 2;

static constexpr int ARC_R = 178;
static constexpr int ARC_W = 32;
static constexpr int POINTER_W = 46;
static constexpr int POINTER_DEG = 8;

// Colours, dark theme
inline lv_color_t bg() { return lv_color_hex(0x000000); }
inline lv_color_t text() { return lv_color_hex(0xFFFFFF); }
inline lv_color_t muted() { return lv_color_hex(0xB4BAC2); }
inline lv_color_t track() { return lv_color_hex(0x264564); }
inline lv_color_t finger() { return lv_color_hex(0x3698FA); }

// Traditional Chinese only for now. Every character has to be in the text font.
static constexpr const char *TEXT_TEST = "裝置測試";

}  // namespace esphome::knob_remote::style
