#pragma once

#include <cstdint>
#include <string>

#include "knob_remote_texts.h"  // made from locales/ when ESPHome compiles, see build_texts.py

// The texts of the device in every language. They are in locales/, one file for each language with the same keys. The
// key timer.paused is Text::TIMER_PAUSED here.

namespace esphome::knob_remote {

/// In the order of LANGUAGES in build_texts.py
enum class Language : uint8_t { TRADITIONAL_CHINESE, SIMPLIFIED_CHINESE, ENGLISH };

/// The one in use. Changes with the settings.
inline Language language = Language::TRADITIONAL_CHINESE;

inline const char *tr(Text text) {
  return TRANSLATIONS[static_cast<uint8_t>(language)][static_cast<uint16_t>(text)];
}

/// Puts a value into a text such as "{count} min"
inline std::string tr(Text text, const std::string &value) {
  std::string result = tr(text);
  const size_t start = result.find('{'), end = result.find('}');
  return start == std::string::npos || end == std::string::npos ? result : result.replace(start, end - start + 1, value);
}
inline std::string tr(Text text, long value) { return tr(text, std::to_string(value)); }

}  // namespace esphome::knob_remote
