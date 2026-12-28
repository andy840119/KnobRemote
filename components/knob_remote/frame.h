#pragma once

#include <array>
#include <vector>

#include "beam.h"

#include "esphome/components/lvgl/lvgl_esphome.h"
#include "esphome/core/hal.h"

namespace esphome::knob_remote {

/// Puts a complete picture together before it goes to the screen.
///
/// LVGL draws a large change in parts, one draw buffer at a time. Sent one by one, each part is visible before
/// the next one is drawn. Here the parts are collected in PSRAM and sent together, at the moment when the screen
/// does not read those rows (see Beam). LVGL keeps its small draw buffer in the faster internal memory.
class Frame {
 public:
  /// The refresh signal of the screen. Without it, the picture is complete but not in step with the screen.
  void set_te_pin(InternalGPIOPin *pin) { this->te_pin_ = pin; }
  /// The screen reads the picture from the bottom, as it does when mirrored vertically
  void set_from_bottom(bool from_bottom) { this->from_bottom_ = from_bottom; }
  bool is_from_bottom() const { return this->from_bottom_; }
  /// Whether to wait for the refresh signal, for testing
  void set_in_step(bool in_step) { this->in_step_ = in_step; }
  bool is_in_step() const { return this->in_step_; }

  /// About the pictures that were sent since the last reset, for testing
  struct Statistics {
    uint32_t pictures{0};
    uint32_t torn{0};     ///< the screen was reading the rows while they were sent, so it showed two pictures at once
    uint32_t longest{0};  ///< µs to send one
  };
  const Statistics &statistics() const { return this->statistics_; }
  /// Where the time of one picture went, in µs
  struct Times {
    uint32_t other;  ///< since the picture before: moving the parts, the knob, the web page, or nothing to draw
    uint32_t draw, wait, send;  ///< wait: for the screen, see Beam
  };
  /// The newest pictures. Number `i` (see sent()) is at i % size.
  const std::array<Times, 48> &times() const { return this->times_; }
  /// All pictures since the start
  uint32_t sent() const { return this->sent_; }
  void reset_statistics() { this->statistics_ = {}; }
  /// The picture that is on the screen, or nullptr. RGB565, row by row.
  const uint8_t *picture() const { return this->pixel_size_ == 2 ? this->picture_ : nullptr; }
  size_t picture_size() const { return this->width_ * this->height_ * this->pixel_size_; }
  int width() const { return this->width_; }
  int height() const { return this->height_; }
  bool is_swapped() const { return this->swapped_; }  ///< the high byte of each pixel comes first
  /// µs between two pictures of the screen, or 0 without a refresh signal
  uint32_t refresh_period() const;

  void setup(lvgl::LvglComponent *lvgl);
  void dump_config() const;
  /// Reports once what the refresh signal does
  void loop(uint32_t now);

 protected:
  /// Sent at once; the draw rounding of the screen must divide it
#ifdef USE_ESP32
  static constexpr int CHUNK_ROWS = 16;
#else
  static constexpr int CHUNK_ROWS = 480;  // the simulator shows every chunk at once, so use the whole picture
#endif

  struct Signal {
    volatile uint32_t at{0}, period{0}, count{0};
    static void pulse(Signal *signal);
  };

  void collect_(const lv_area_t &area, const uint8_t *pixels);
  void send_(lv_display_t *display);
  void send_part_(lv_display_t *display, const lv_area_t &part);
  Beam beam_() const;
  void wait_for_beam_(int first, int end);

  InternalGPIOPin *te_pin_{nullptr};
  Signal signal_;
  bool from_bottom_{false};
  bool in_step_{true};
  bool reported_{false};
  Statistics statistics_;
  uint32_t sent_{0};
  std::array<Times, 48> times_{};
  uint32_t started_{0}, ended_{0};  ///< µs: when LVGL began with this picture, and when the last one was sent
  int width_{0}, height_{0};
  size_t pixel_size_{0};
  bool swapped_{false};
  uint8_t *picture_{nullptr};
  uint8_t *chunk_{nullptr};
  std::vector<lv_area_t> areas_;
};

}  // namespace esphome::knob_remote
