#pragma once

#include "esphome/core/defines.h"

#ifdef USE_ESP32
#include <sdkconfig.h>
#endif
// `enable_light_sleep` of ESPHome's esp32_power_management
#if defined(USE_ESP32) && CONFIG_FREERTOS_USE_TICKLESS_IDLE && CONFIG_PM_LIGHT_SLEEP_CALLBACKS
#define KNOB_REMOTE_LIGHT_SLEEP

#include <atomic>
#include <vector>

#include <driver/gpio.h>
#include <esp_err.h>

namespace esphome::knob_remote {

/// Lets the knob and the touchscreen wake the chip from its light sleep, which stops the timers and counters that read
/// them otherwise. A pin wakes it when it changes from the level that it has at the start of the rest.
class WakePins {
 public:
  void add(int pin) { this->pins_.push_back(static_cast<gpio_num_t>(pin)); }
  bool empty() const { return this->pins_.empty(); }

  /// Once, after the other parts have set up their pins. ESPHome has to use an interrupt of a pin already.
  void setup();
  void arm();
  void disarm();
  /// True once after one of the pins changed
  bool take() { return this->woken_.exchange(false); }

 protected:
  static void on_level_(void *pin);
  static esp_err_t on_wake_(int64_t slept_us, void *self);

  std::vector<gpio_num_t> pins_;
  static inline std::atomic<bool> woken_{false};
};

}  // namespace esphome::knob_remote

#endif
