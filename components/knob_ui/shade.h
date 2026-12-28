#pragma once

#include <memory>
#include <string>
#include <vector>

#include "indicator.h"
#include "middle_options.h"
#include "ring.h"

// container-shade, see design/device/ui-library/container/shade/

namespace esphome::knob_ui {

/// What a tap on the shade hits
enum class ShadePart : uint8_t { PREVIOUS, CURRENT, NEXT, OUTSIDE };

/// Comes down over three quarters of the screen below it, which is dimmed. The time and the battery are at the top, and
/// below them the settings and tools as MiddleOptions.
class ContainerShade {
 public:
  explicit ContainerShade(Canvas &canvas) : canvas_(canvas) {}
  ContainerShade(const ContainerShade &) = delete;
  ContainerShade &operator=(const ContainerShade &) = delete;
  ~ContainerShade() { this->clear_(); }

  void setup(lv_obj_t *screen);
  void open(const std::vector<MiddleOptions::Option> &options, int current);
  void close();
  /// Follow a finger, see drag.h. `moved` is design px since grab(), down. release() opens it all the way.
  void grab();
  void drag(float moved);
  void release();
  /// The same for the items. `moved` is to the right.
  void grab_items() { this->options_->grab(); }
  void drag_items(float moved) { this->options_->drag(moved); }
  void release_items() { this->options_->release(); }
  /// Without an animation
  void remove() { this->clear_(); }
  bool is_open() const { return this->open_; }

  /// Empty while the time is not known
  void set_time(const std::string &time);
  /// nullptr for a device without a battery
  void set_battery(const IndicatorBattery::Value *battery);
  void set_text(int index, const std::string &text) { this->options_->set_text(index, text); }
  void move_to(int current);
  void flash_limit() { this->pages_->flash_limit(); }
  ShadePart part_at(int x, int y) const;

 protected:
  static void slide_step(void *shade, int32_t tenths);
  void clear_();
  void place_top_();
  void set_offset_(float offset);
  lv_obj_t *block_(int top, int end, lv_color_t color);

  Canvas &canvas_;
  lv_obj_t *root_{nullptr}, *dim_{nullptr}, *body_{nullptr}, *top_{nullptr}, *time_{nullptr};
  std::unique_ptr<IndicatorBattery> battery_;
  std::unique_ptr<MiddleOptions> options_;
  std::unique_ptr<RingPage> pages_;
  bool open_{false}, has_battery_{false};
  float offset_{-style::SHADE_H}, grab_{0};
};

}  // namespace esphome::knob_ui
