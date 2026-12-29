#pragma once

#include <lvgl.h>

#include "esphome/components/knob_ui/theme.h"

// Texts of the screens, and the sizes of the tests. What every screen shares is in knob_ui/theme.h.

namespace esphome::knob_remote::style {

using namespace knob_ui::style;

// Test screens
static constexpr int BAR_W = 36;         ///< of the bars that move over the screen

static constexpr uint32_t ROTATE_CLOSE_MS = 2000;  ///< a full-screen UI that the knob opened closes this long after it

// Texts. Traditional Chinese only for now. Every character has to be in the text fonts.
static constexpr const char *TEXT_ON = "開啟";
static constexpr const char *TEXT_OFF = "關閉";
static constexpr const char *TEXT_OK = "OK";
static constexpr const char *TEXT_BACK = "返回";
static constexpr const char *TEXT_TURN_TO_RUN = "轉動旋鈕觸發";
static constexpr const char *TEXT_OFFLINE = "已斷線";
static constexpr const char *TEXT_EMPTY = "尚未設定";
static constexpr const char *TEXT_ADD_PAGE = "請到後台新增頁面";
static constexpr const char *TEXT_CONNECTING = "連線中";
static constexpr const char *TEXT_WAIT_FOR_HA = "等待 HA 連線";
static constexpr const char *TEXT_BRIGHTNESS = "螢幕亮度";
static constexpr const char *TEXT_COUNTDOWN = "倒數計時";
static constexpr const char *TEXT_COUNTDOWN_RUNNING = "倒數中";
static constexpr const char *TEXT_COUNTDOWN_PAUSED = "已暫停";
static constexpr const char *TEXT_TIME_IS_UP = "時間到";
static constexpr const char *TEXT_UNKNOWN = "—";

// Tests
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
