#pragma once

#include <array>
#include <cstdint>
#include <string>

#include "recorder.h"

namespace esphome::knob_remote {

/// Shows on the device how fast it draws: pictures per second, a chart of the time that each picture took, and how busy
/// the processor is. It is written into the finished picture, so LVGL does not have to draw anything for it.
class Monitor {
 public:
  /// Where the time of one picture went, in µs
  struct Times {
    uint32_t draw, send, wait;  ///< wait: for the screen, see Beam
    uint32_t other;             ///< since the picture before: moving the parts, the knob, the web page, or nothing to draw
    uint32_t pixels{0};         ///< that were sent
    uint32_t total() const { return this->draw + this->send + this->wait + this->other; }
  };
  /// The pictures of one movement, without the first one, which comes after a rest
  struct Movement {
    uint32_t pictures{0}, longest{0};  ///< longest in µs
    uint64_t draw{0}, send{0}, wait{0}, other{0};
    uint64_t total() const { return this->draw + this->send + this->wait + this->other; }
  };
  struct Shown {
    bool fps{false}, chart{false}, cpu{false};  ///< the last two only together with the first
  };
  struct Area {
    int x1, y1, x2, y2;  ///< with the last pixel
  };

  void set_shown(const Shown &shown) { this->shown_ = shown; }
  const Shown &shown() const { return this->shown_; }
  /// Whether it is on the screen. Hidden, it keeps what is chosen.
  void set_active(bool active) { this->active_ = active; }
  bool is_on() const { return this->active_ && this->shown_.fps; }
  bool is_measuring() const { return this->is_on() || this->recorder_.is_running(); }
  /// The newest one. A single change of the screen is not a movement.
  const Movement &movement() const { return this->movement_; }
  Recorder &recorder() { return this->recorder_; }
  const Recorder &recorder() const { return this->recorder_; }

  /// Measures the processor
  void loop(uint32_t now);
  void add(Times times);
  /// `swapped`: the high byte of each pixel comes first
  Area draw(uint16_t *picture, int width, bool swapped);

 protected:
  static constexpr int BAR = 2;  ///< px
  static constexpr uint32_t MIN_MOVEMENT = 5;  ///< pictures
  static constexpr int PICTURES = 48, SAMPLES = 46, CORES = 2;

  struct Target;
  void draw_chart_(const Target &target, int left, int top) const;
  void draw_cpu_(const Target &target, int left, int top) const;

  Shown shown_;
  bool active_{false};
  Recorder recorder_;

  std::array<Times, PICTURES> times_{};
  uint32_t count_{0};
  Movement current_, movement_;
  uint32_t recent_{0}, recent_us_{0};  ///< pictures since the numbers changed, and their time
  int fps_{-1}, ms_{-1};               ///< the numbers on the screen, -1: not known

  /// Percent. ESPHome, and so LVGL, runs on core 1.
  std::array<std::array<uint8_t, CORES>, SAMPLES> cpu_{};
  uint32_t samples_{0}, sampled_at_{0};
  std::array<uint32_t, CORES> idle_{};
  uint32_t idle_at_{0};
  int cores_{1};
};

}  // namespace esphome::knob_remote
