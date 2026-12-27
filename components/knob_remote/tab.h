#pragma once

#include <cstddef>
#include <cstdint>

namespace esphome::knob_remote {

/// One test. The web page has a section for each, and the device shows the screen of the chosen one.
enum class Tab : uint8_t { KNOB, TOUCH, SCREEN, VIBRATION, SPEAKER, MICROPHONE, LIGHTS, BATTERY };

static constexpr size_t TABS = 8;
/// The names in the HTTP API, in the order of Tab
static constexpr const char *TAB_KEYS[TABS] = {"knob",    "touch",      "display", "vibration",
                                                  "speaker", "microphone", "lights",  "battery"};

}  // namespace esphome::knob_remote
