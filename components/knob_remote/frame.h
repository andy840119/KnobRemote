#pragma once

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
  void send_area_(lv_display_t *display, const lv_area_t &area);
  void wait_for_beam_();

  InternalGPIOPin *te_pin_{nullptr};
  Signal signal_;
  bool from_bottom_{false};
  bool reported_{false};
  int width_{0}, height_{0};
  size_t pixel_size_{0};
  uint8_t *picture_{nullptr};
  uint8_t *chunk_{nullptr};
  std::vector<lv_area_t> areas_;
};

}  // namespace esphome::knob_remote
