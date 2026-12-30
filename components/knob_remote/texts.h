#pragma once

#include <cstdint>

// The texts of the remote control in every language. Every character has to be in the text fonts.

namespace esphome::knob_remote {

enum class Language : uint8_t { TRADITIONAL_CHINESE, SIMPLIFIED_CHINESE, ENGLISH };

/// The one in use. Changes with the settings.
inline Language language = Language::TRADITIONAL_CHINESE;

struct Phrase {
  const char *traditional, *simplified, *english;
};

inline const char *tr(const Phrase &phrase) {
  return language == Language::ENGLISH              ? phrase.english
         : language == Language::SIMPLIFIED_CHINESE ? phrase.simplified
                                                    : phrase.traditional;
}

namespace texts {

inline constexpr Phrase ON{"開啟", "开启", "On"};
inline constexpr Phrase OFF{"關閉", "关闭", "Off"};
inline constexpr Phrase BACK{"返回", "返回", "Back"};
inline constexpr Phrase BRIGHTNESS{"螢幕亮度", "屏幕亮度", "Screen"};
inline constexpr Phrase SETTINGS{"設定", "设置", "Settings"};
inline constexpr Phrase WEB_PAGE{"後台網址", "后台网址", "Web page"};
inline constexpr Phrase NO_ADDRESS{"沒有網路", "没有网络", "No network"};
// In the list of settings, in front of the value
inline constexpr Phrase MENU_BRIGHTNESS{"亮度 ", "亮度 ", "Screen "};
inline constexpr Phrase MENU_SCREEN_OFF{"關螢幕 ", "关屏幕 ", "Sleep "};
inline constexpr Phrase MENU_VIBRATION{"震動 ", "震动 ", "Vibration "};
inline constexpr Phrase MENU_VOLUME{"音量 ", "音量 ", "Volume "};
inline constexpr Phrase VOLUME{"音量", "音量", "Volume"};
inline constexpr Phrase MUTED{"靜音", "静音", "Muted"};
inline constexpr Phrase NEVER{"永不", "永不", "Never"};
inline constexpr Phrase SECONDS_UNIT{" 秒", " 秒", " s"};
inline constexpr Phrase MINUTES_UNIT{" 分鐘", " 分钟", " min"};

inline constexpr Phrase CANCEL{"取消", "取消", "Cancel"};
inline constexpr Phrase COUNTDOWN{"倒數計時", "倒计时", "Timer"};
inline constexpr Phrase COUNTDOWN_RUNNING{"倒數中", "倒计时中", "Running"};
inline constexpr Phrase COUNTDOWN_PAUSED{"已暫停", "已暂停", "Paused"};
inline constexpr Phrase TIME_IS_UP{"時間到", "时间到", "Time is up"};

}  // namespace texts

}  // namespace esphome::knob_remote
