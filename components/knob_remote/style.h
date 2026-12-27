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

// Test screens
static constexpr int METER_DEG = 160;    ///< length of the meter of each microphone
static constexpr int BAR_W = 36;         ///< of the bars that move over the screen
static constexpr int LIGHT_R = 158;      ///< from the middle of the screen to each LED
static constexpr int LIGHT_SIZE_R = 15;

// Colours, dark theme
inline lv_color_t bg() { return lv_color_hex(0x000000); }
inline lv_color_t text() { return lv_color_hex(0xFFFFFF); }
inline lv_color_t muted() { return lv_color_hex(0xB4BAC2); }
inline lv_color_t track() { return lv_color_hex(0x264564); }
inline lv_color_t finger() { return lv_color_hex(0x3698FA); }

// Traditional Chinese only for now. Every character has to be in the text font.
static constexpr const char *TEXT_TABS[] = {"旋鈕", "觸控", "螢幕", "震動", "喇叭", "麥克風", "燈環", "電池"};  // as Tab
static constexpr const char *TEXT_LEFT = "左";
static constexpr const char *TEXT_RIGHT = "右";
static constexpr const char *TEXT_ON_PAGE = "在網頁上操作";

static constexpr const char *TEXT_TOUCH = "碰一下螢幕";
static constexpr const char *TEXT_TAP = "短碰";
static constexpr const char *TEXT_HOLD = "按住";
static constexpr const char *TEXT_HOLD_RELEASE = "放開";
static constexpr const char *TEXT_SWIPE[] = {"往左滑", "往右滑", "往上滑", "往下滑"};  // as Direction

static constexpr const char *TEXT_VIBRATION[] = {"短震動", "長震動"};
static constexpr const char *TEXT_MOTOR_CHECK = "檢查馬達中";
static constexpr const char *TEXT_MOTOR_CHECKED = "檢查完成";
static constexpr const char *TEXT_PLAYING = "播放中";
static constexpr const char *TEXT_PLAYED = "播放完成";
static constexpr const char *TEXT_PLAY_FAILED = "播放失敗";
static constexpr const char *TEXT_MIC_STARTING = "啟動中";
static constexpr const char *TEXT_MIC_FAILED = "沒有訊號";
static constexpr const char *TEXT_BATTERY[] = {"量測中", "", "USB 供電", "讀數異常"};  // as Battery::State
static constexpr const char *TEXT_ABOUT = "約";
static constexpr const char *TEXT_LIGHTS[] = {"關閉", "紅色", "綠色", "藍色", "白色", ""};  // as Lights::Mode

}  // namespace esphome::knob_remote::style
