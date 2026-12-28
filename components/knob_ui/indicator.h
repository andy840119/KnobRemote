#pragma once

#include "canvas.h"

// Small signs about the device, for use inside of other parts. See design/device/ui-library/indicator/

namespace esphome::knob_ui {

/// indicator-battery: green while it charges and when it is full, red when it is low
class IndicatorBattery {
 public:
  struct Value {
    int level{0};  ///< percent
    bool charging{false};
    bool percent{false};  ///< also as a number
  };
  IndicatorBattery(Canvas &canvas, lv_obj_t *parent);
  void set(const Value &value);
  void set_shown(bool shown);
  /// What the eye sees: the icon has empty space at its sides
  float width() const;
  /// `left` is where it starts, `y` its middle
  void place(float left, float y);

 protected:
  float icon_width_() const;
  Canvas &canvas_;
  Value value_;
  lv_obj_t *icon_, *text_;
};

}  // namespace esphome::knob_ui
