#pragma once

#include <algorithm>
#include <cmath>

#include "esphome/core/defines.h"
#include "esphome/core/hal.h"

#ifdef USE_LIGHT
#include "esphome/components/light/light_state.h"
#endif

namespace esphome::knob_remote {

/// The light of the screen, in percent. Without a light it only remembers the number, as in the simulator.
class Backlight {
 public:
#ifdef USE_LIGHT
  void set_light(light::LightState *light) { this->light_ = light; }
#endif
  int get() const {
#ifdef USE_LIGHT
    if (this->light_ != nullptr && !this->is_held_)
      return std::lround(this->light_->remote_values.get_brightness() * 100);
#endif
    return this->percent_;
  }
  /// Slowly, and also off with 0. The settings keep this one, so the light does not have to save it.
  void fade(int percent) {
    if (percent > 0)
      this->percent_ = percent;
#ifdef USE_LIGHT
    if (this->light_ == nullptr)
      return;
    if (this->is_held_ && percent > 0)
      return;  // loop() does it
    this->is_held_ = false;
    auto call = this->light_->make_call();
    call.set_state(percent > 0);
    if (percent > 0)
      call.set_brightness(percent / 100.0f);
    call.set_transition_length(200);
    call.set_save(false);
    call.perform();
#endif
  }
  /// Never off, because the screen could then not be read
  void set(int percent) {
    this->percent_ = std::clamp(percent, 1, 100);
#ifdef USE_LIGHT
    if (this->light_ != nullptr && !this->is_held_) {
      this->light_->make_call()
          .set_state(true)
          .set_brightness(this->percent_ / 100.0f)
          .set_transition_length(0)
          .perform();
    }
#endif
  }
  /// The light only turns on after this time, because the screen has nothing to show yet
  void hold(uint32_t ms) {
#ifdef USE_LIGHT
    this->is_held_ = true;
    this->held_at_ = millis();
    this->hold_ms_ = ms;
#endif
  }
  void loop() {
#ifdef USE_LIGHT
    if (!this->is_held_ || millis() - this->held_at_ < this->hold_ms_)
      return;
    this->is_held_ = false;
    this->fade(this->percent_);
#endif
  }

 protected:
#ifdef USE_LIGHT
  bool is_held_{false};
  uint32_t held_at_{0}, hold_ms_{0};
  light::LightState *light_{nullptr};
#endif
  int percent_{100};
};

}  // namespace esphome::knob_remote
