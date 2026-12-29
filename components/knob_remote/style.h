#pragma once

#include <lvgl.h>

#include "esphome/components/knob_ui/theme.h"

// Texts of the screens, and the sizes of the tests. What every screen shares is in knob_ui/theme.h.

namespace esphome::knob_remote::style {

using namespace knob_ui::style;

// Test screens
static constexpr int BAR_W = 36;         ///< of the bars that move over the screen

static constexpr uint32_t ROTATE_CLOSE_MS = 2000;  ///< a full-screen UI that the knob opened closes this long after it

// The tests are in Traditional Chinese only, the other texts are in texts.h.
// Every character has to be in the text fonts.
static constexpr const char *TEXT_OK = "OK";
static constexpr const char *TEXT_UNKNOWN = "—";
static constexpr const char *TEXT_TABS[] = {"旋鈕", "觸控", "螢幕", "震動", "喇叭", "麥克風", "燈環", "電池", "SD 卡"};  // as Tab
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
static constexpr const char *TEXT_SD_TESTING = "測試中";
static constexpr const char *TEXT_SD_PASSED = "讀寫正常";
static constexpr const char *TEXT_SD_ERRORS[] = {"",         "找不到卡", "卡片錯誤", "格式不支援",
                                                 "寫入失敗", "讀取失敗", "內容不同", "刪除失敗"};  // as SdError
static constexpr const char *TEXT_ABOUT = "約";
static constexpr const char *TEXT_LIGHTS[] = {"關閉", "紅色", "綠色", "藍色", "白色", ""};  // as Lights::Mode

}  // namespace esphome::knob_remote::style
