#pragma once

#include "esphome/core/defines.h"

#if defined(USE_ESP32) && defined(USE_SENSOR)

#include <atomic>

#include <driver/pulse_cnt.h>
#include <esp_timer.h>

#include "knob_switch.h"

#include "esphome/components/sensor/sensor.h"
#include "esphome/core/component.h"

namespace esphome::knob_remote {

/// Publishes the position of the knob: steps to the right minus steps to the left.
/// A timer reads the lines, because drawing a screen can keep loop() busy for longer than a step takes.
/// Pulse counters of the chip notice what is too short for the timer.
class KnobSensor final : public sensor::Sensor, public Component {
 public:
  void set_pins(int right, int left) {
    this->right_.pin = right;
    this->left_.pin = left;
  }
  /// Stops reading the lines, so that the chip can sleep. What happens meanwhile is not counted.
  void rest();
  void resume();
  int right_pin() const { return this->right_.pin; }
  int left_pin() const { return this->left_.pin; }
  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

 protected:
  struct Line {
    int pin{-1};
    pcnt_unit_handle_t counter{nullptr};
    int count{0};

    bool setup();
    void run(bool on);
    bool is_low() const;
    /// True when the line went low since the last call
    bool has_pulsed();
  };
  static void sample(void *arg);

  Line right_, left_;
  KnobSwitch switch_;  // only used by the timer
  std::atomic<int> position_{0};
  int published_{0};
  esp_timer_handle_t timer_{nullptr};
};

}  // namespace esphome::knob_remote

#endif
