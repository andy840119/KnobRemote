#pragma once

#include <string>
#include <vector>

#include "container.h"

// middle-options, see design/device/ui-library/middle/options/

namespace esphome::knob_ui {

/// One out of a few. The current one is in the middle and its neighbours are beside it. Every one has its colour, and
/// leaning lines are between them. The backgrounds move faster than the content.
class MiddleOptions final : public Part {
 public:
  enum class Direction : uint8_t {
    VERTICAL,    ///< with names, for a Select
    HORIZONTAL,  ///< with icons, and a value for the current one. For the shade.
  };
  struct Option {
    std::string text;  ///< the name, or the value with HORIZONTAL
    int hue{HUE_NONE};
    std::string icon;  ///< only with HORIZONTAL: the character itself, see Canvas::glyph()
  };

  /// In a full-screen UI, with RingPage on the right side
  MiddleOptions(ContainerOverlay &container, std::vector<Option> options);
  /// On a layer as large as the screen
  MiddleOptions(Canvas &canvas, lv_obj_t *parent, Direction direction, std::vector<Option> options);
  ~MiddleOptions() override;
  void stop() override;

  /// Shows it at once
  void set(int current);
  /// With an animation, from where it is
  void move_to(int current);
  /// Follow a finger, see drag.h. `moved` is design px since grab(), down or to the right.
  void grab();
  void drag(float moved);
  void release() { this->move_to(this->current_); }
  void set_text(int index, const std::string &text);
  const std::vector<Option> &options() const { return this->options_; }

 protected:
  static void step(void *options, int32_t ms);
  static void draw(lv_event_t *event);
  void draw_(lv_layer_t *layer, const lv_area_t &area) const;
  void place_();

  Canvas &canvas_;
  Direction direction_;
  std::vector<Option> options_;
  lv_obj_t *row_;  ///< the backgrounds
  /// Only three can be seen at the same time
  struct Slot {
    int index{-1};
    lv_obj_t *icon, *text;  ///< in the middle
    lv_obj_t *side;         ///< smaller, beside it
  } slots_[3];
  int current_{0};
  // Which option is in the middle. Fractions while they move.
  float back_{0}, front_{0}, back_from_{0}, front_from_{0};
  float drawn_{NAN};  ///< `back_` of the backgrounds on the screen
  float grab_{0};
};

}  // namespace esphome::knob_ui
