#pragma once

#include <functional>

#include "canvas.h"

namespace esphome::knob_ui {

/// Shows a value that comes in steps, from the knob or the touchscreen, as an even movement. Every picture on the way
/// is calculated, whether or not something new comes in. It takes as long as the time between the last two steps, so
/// it arrives when the next one is expected, and rests when there is none.
class Glide {
 public:
  using Show = std::function<void(float at)>;
  explicit Glide(Show show) : show_(std::move(show)) {}
  Glide(const Glide &) = delete;
  Glide &operator=(const Glide &) = delete;
  ~Glide() { this->stop(); }

  /// Go on from here with the next to(). Shows nothing.
  void start(float at);
  /// Moves there, or appears there when nothing was shown before
  void to(float target);
  void jump(float target);
  void stop();
  float at() const { return this->at_; }  ///< NAN: nothing was shown yet

 protected:
  static void step(void *glide, int32_t part);

  Show show_;
  float at_{NAN}, from_{0}, target_{0};
  uint32_t changed_at_{0};
};

}  // namespace esphome::knob_ui
