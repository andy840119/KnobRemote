#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "config.h"
#include "countdown.h"

#include "esphome/components/knob_ui/container.h"
#include "esphome/components/knob_ui/middle.h"
#include "esphome/components/knob_ui/middle_fields.h"
#include "esphome/components/knob_ui/middle_options.h"
#include "esphome/components/knob_ui/ring.h"
#include "esphome/components/knob_ui/ring_bottom.h"
#include "esphome/components/knob_ui/shade.h"

namespace esphome::knob_remote {

/// What the pull-down shade shows
struct Shade {
  std::vector<knob_ui::MiddleOptions::Option> items;  ///< the settings and tools
  int current{0};
  std::string time;  ///< empty: not known yet
  int battery{-1};   ///< %, or -1 while nothing is known about it
};

/// One of the numbers of a countdown
enum class TimeField : uint8_t { NONE, HOURS, MINUTES, SECONDS };

/// Rounded up: "05:00", or "1:05:00" from one hour on
std::string format_time(uint32_t ms);

/// Shows Home, the shade and the full-screen UIs with the parts of the UI library, and nothing else. Remote
/// decides what to show.
class Screens {
 public:
  explicit Screens(knob_ui::Canvas &canvas) : canvas_(canvas), shade_(canvas), overlay_(canvas) {}

  void setup(lv_obj_t *screen);
  /// For everything that is shown from then on
  void use_theme(bool light);
  /// Something else is on top of all of this, so it needs no drawing
  void set_covered(bool covered) { lv_obj_set_hidden(this->root_, covered); }

  // --- Pull-down shade ---
  void open_shade(const Shade &shade);
  /// Update the texts, and move to another item
  void refresh_shade(const Shade &shade);
  /// For the finger, and for what a tap hits
  knob_ui::ContainerShade &shade() { return this->shade_; }

  // --- Full-screen UI ---
  /// A setting of the device. It stays the same until the UI closes.
  void show_overlay(const Control &control);
  /// enter: the ring comes in from the edge. Without it, the screen only changes its state. `name` can be empty.
  /// held: the finger is on this number, and the knob changes only that one. The ring then shows this number.
  void show_countdown(const Countdown &countdown, const TimeSteps &steps, const std::string &name, int hue,
                      TimeField held, uint32_t now, bool enter);
  /// `held` has to be the same. added: seconds that the knob just added or took away, shown instead of the name, or 0
  void refresh_countdown(const Countdown &countdown, const TimeSteps &steps, TimeField held, int added, uint32_t now);
  /// The number of the countdown at this px
  TimeField time_field_at(int x, int y) const;
  /// On Home, at the top: how much time a timer has left. Hidden without a text.
  void show_timer_left(const std::string &text, int hue);
  bool is_on_timer_left(int x, int y) const;
  /// The timer got more time than it ever had
  void push_over() {
    if (this->view_.level != nullptr)
      this->view_.level->push_over();
  }
  void show_time_is_up(const std::string &name);
  /// Where to find the web page. `ip` is empty without a network.
  void show_address(const std::string &name, const std::string &ip, int hue);
  void hide_overlay();
  void refresh_overlay();
  knob_ui::OverlayPart overlay_part_at(int x, int y) const { return this->overlay_.part_at(x, y); }

  /// The knob has changed the number: its arrow lights up
  void turned_field(bool up);
  // The options follow a finger, see knob_ui/drag.h
  void grab_overlay();
  void drag_overlay(float moved);
  void release_overlay();

  /// Turned past the end: the pointer or the tick of the current page turns red for a moment
  void flash_limit();

  // --- For Remote ---
  const char *glyph(const char *name) const { return this->canvas_.glyph(name); }
  /// From px of the screen to the design canvas
  float to_design(int px) const {
    return static_cast<float>(px) * knob_ui::style::CANVAS / this->canvas_.px(knob_ui::style::CANVAS);
  }

 protected:
  void open_overlay_(bool to_edge);

  knob_ui::Canvas &canvas_;
  lv_obj_t *screen_{nullptr};
  lv_obj_t *root_{nullptr};
  lv_obj_t *below_{nullptr};  ///< everything that a full-screen UI covers

  knob_ui::ContainerShade shade_;
  int shade_current_{0};

  // The time that is left, on Home
  lv_obj_t *timer_layer_{nullptr}, *timer_arc_, *timer_text_;
  std::string timer_left_;
  int timer_hue_{0};

  // The parts of the full-screen UI. They belong to it; the ones that it does not have are nullptr.
  knob_ui::ContainerOverlay overlay_;
  struct View {
    const Control *control{nullptr};
    knob_ui::RingLevel *level{nullptr};
    knob_ui::RingTicks *ticks{nullptr};
    knob_ui::RingPage *pages{nullptr};
    knob_ui::MiddleOptions *options{nullptr};
    int option{0};  ///< the one in the middle
    knob_ui::MiddleFields *fields{nullptr};
    knob_ui::MiddleValue *value{nullptr};
    lv_obj_t *action{nullptr};  ///< what a tap in the middle does
    std::string title;
  } view_;
};

}  // namespace esphome::knob_remote
