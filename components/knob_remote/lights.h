#pragma once

#include <cstdint>
#include <vector>

#include "esphome/core/color.h"
#include "esphome/core/defines.h"

#ifdef USE_LIGHT
#include "esphome/components/light/addressable_light.h"
#endif

namespace esphome::knob_remote {

/// Tests the ring of LEDs: all in one colour, or one after the other to find their order.
/// It only takes over the light between start() and stop(). Without one (simulator) it only calculates.
class Lights {
 public:
  enum class Mode : uint8_t { OFF, RED, GREEN, BLUE, WHITE, ONE_BY_ONE };
  static constexpr const char *MODE_KEYS[] = {"off", "red", "green", "blue", "white", "one_by_one"};
  static constexpr size_t MODES = 6;

#ifdef USE_LIGHT
  void set_light(light::LightState *state) { this->state_ = state; }
#endif

  /// Whether the second LED is to the right of the first one, looking at the front
  void set_clockwise(bool clockwise) { this->clockwise_ = clockwise; }

  void start();
  void stop();
  void set_mode(Mode mode, uint32_t now);
  /// Returns true when the LEDs changed
  bool loop(uint32_t now);

  Mode mode() const { return this->mode_; }
  /// The LED that is on in ONE_BY_ONE, from 0
  size_t current() const { return this->current_; }
  /// Clockwise from the first LED, for the screen. The LEDs have another brightness.
  const std::vector<Color> &colors() const { return this->colors_; }

 protected:
  static constexpr uint32_t STEP_MS = 700;
  // Of 255. All LEDs together are kept dark, to go easy on the battery. A single one can be bright, and the others
  // glow a little, so that it is easy to see which one it is.
  static constexpr uint8_t BRIGHTNESS = 48;
  static constexpr uint8_t BRIGHTNESS_ONE = 255;
  static constexpr uint8_t BRIGHTNESS_OTHERS = 10;

  void show_();

#ifdef USE_LIGHT
  light::AddressableLight *strip_() const {
    return static_cast<light::AddressableLight *>(this->state_->get_output());
  }
  light::LightState *state_{nullptr};
#endif
  bool clockwise_{true};
  Mode mode_{Mode::OFF};
  size_t current_{0};
  uint32_t moved_at_{0};
  std::vector<Color> colors_;
};

}  // namespace esphome::knob_remote
