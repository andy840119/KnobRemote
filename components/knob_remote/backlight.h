#pragma once

#include <algorithm>
#include <cmath>

#include "esphome/core/defines.h"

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
    if (this->light_ != nullptr)
      return std::lround(this->light_->remote_values.get_brightness() * 100);
#endif
    return this->percent_;
  }
  /// Never off, because the screen could then not be read
  void set(int percent) {
    this->percent_ = std::clamp(percent, 1, 100);
#ifdef USE_LIGHT
    if (this->light_ != nullptr) {
      this->light_->make_call()
          .set_state(true)
          .set_brightness(this->percent_ / 100.0f)
          .set_transition_length(0)
          .perform();
    }
#endif
  }

 protected:
#ifdef USE_LIGHT
  light::LightState *light_{nullptr};
#endif
  int percent_{100};
};

}  // namespace esphome::knob_remote
