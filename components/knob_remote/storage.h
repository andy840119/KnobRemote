#pragma once

#include <string>

namespace esphome::knob_remote {

/// Keeps the settings when the power is off. ESPHome's preferences need a fixed size, and the settings do not
/// have one, so this uses NVS directly on the ESP32 and a file on the host platform.
std::string load_config();
bool save_config(const std::string &json);

}  // namespace esphome::knob_remote
