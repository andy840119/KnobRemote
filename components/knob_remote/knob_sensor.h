#pragma once

#include "esphome/core/defines.h"

#if defined(USE_ESP32) && defined(USE_SENSOR)

#include <atomic>

#include <esp_timer.h>

#include "knob_switch.h"

#include "esphome/components/sensor/sensor.h"
#include "esphome/core/component.h"

namespace esphome::knob_remote {

/// Publishes the position of the knob: steps to the right minus steps to the left.
/// A timer reads the lines, because drawing a screen can keep loop() busy for longer than a step takes.
class KnobSensor final : public sensor::Sensor, public Component {
 public:
  void set_pins(int right, int left) {
    this->right_ = right;
    this->left_ = left;
  }
  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

 protected:
  static void sample(void *arg);

  int right_{-1}, left_{-1};
  KnobSwitch switch_;  // only used by the timer
  std::atomic<int> position_{0};
  int published_{0};
  esp_timer_handle_t timer_{nullptr};
};

}  // namespace esphome::knob_remote

#endif
