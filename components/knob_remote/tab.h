#pragma once

#include <cstddef>
#include <cstdint>

namespace esphome::knob_remote {

/// One test. The web page has a section for each, and the device shows the screen of the chosen one.
enum class Tab : uint8_t { KNOB, TOUCH, SCREEN, VIBRATION, SPEAKER, MICROPHONE, LIGHTS };

static constexpr size_t TABS = 7;
/// The names in the HTTP API, in the order of Tab
static constexpr const char *TAB_KEYS[TABS] = {"knob",    "touch",      "display", "vibration",
                                                  "speaker", "microphone", "lights"};

}  // namespace esphome::knob_remote
