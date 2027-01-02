#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "config.h"
#include "countdown.h"
#include "reading.h"

#include "esphome/components/knob_ui/card.h"
#include "esphome/components/knob_ui/container.h"
#include "esphome/components/knob_ui/middle.h"
#include "esphome/components/knob_ui/middle_fields.h"
#include "esphome/components/knob_ui/middle_options.h"
#include "esphome/components/knob_ui/panel.h"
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

/// Shows Home, the panels, the shade and the full-screen UIs with the parts of the UI library, and nothing else. Remote
/// decides what to show.
class Screens {
 public:
  explicit Screens(knob_ui::Canvas &canvas) : canvas_(canvas), shade_(canvas), reading_(canvas), overlay_(canvas) {}

  void setup(lv_obj_t *screen);
  /// For everything that is shown from then on
  void use_theme(bool light);
  /// Something else is on top of all of this, so it needs no drawing
  void set_covered(bool covered) { lv_obj_set_hidden(this->root_, covered); }

  // --- The screens below the full-screen UI ---
  /// Without any page: says what is missing. The URL of the web page is always shown.
  void show_empty(const std::string &url, bool connected, int hue);
  /// direction: 1 slides to this card as the next one, -1 as the previous one, 0 shows it at once
  void show_home(const Config &config, size_t page_index, bool offline, int direction);
  void show_panel(const Config &config, const Page &page, size_t panel_index, const Control *focus, bool offline,
                  int direction);
  /// Update the values on the current screen without making it again
  void refresh();

  // They follow a finger, see knob_ui/drag.h. `moved` is design px since grab().
  void grab();
  void drag_home(const Config &config, size_t page_index, bool offline, float moved);
  void drag_panel(const Config &config, const Page &page, size_t panel_index, bool offline, float moved);
  void release();

  /// The index of the control on the current panel, or one of the constants in PanelLayout
  int control_at(int x, int y) const { return knob_ui::PanelLayout::item_at(this->canvas_, this->items_, x, y); }

  // --- Pull-down shade ---
  void open_shade(const Shade &shade);
  /// Update the texts, and move to another item
  void refresh_shade(const Shade &shade);
  /// For the finger, and for what a tap hits
  knob_ui::ContainerShade &shade() { return this->shade_; }

  // --- Full-screen UI ---
  /// held: a finger holds the control, so the knob can run a Button
  void show_overlay(const Control &control, int hue, bool held);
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
  /// Low, or so empty that the device turns off now
  void show_battery_warning(bool is_empty);
  /// Where to find the web page. `ip` is empty without a network.
  void show_address(const std::string &name, const std::string &ip, int hue);
  void hide_overlay();
  void refresh_overlay();
  /// The ring lights up: the action was sent
  void play_trigger();
  /// Light up − or + for a moment
  void flash_side(bool plus);
  knob_ui::OverlayPart overlay_part_at(int x, int y) const { return this->overlay_.part_at(x, y); }

  /// The number of the date that is at this px, as Moment::Field, or -1
  int field_at(int x, int y) const;
  /// The knob has changed the number: its arrow lights up
  void turned_field(bool up);
  /// The weather slides to the current day. 1: it is the next one, -1: the previous one
  void change_day(int direction) { this->reading_.change_day(direction); }
  bool is_on_card(int x, int y) const { return this->reading_.is_inside(x, y); }
  // The options of a Select and the days of the weather follow a finger, see knob_ui/drag.h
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
  enum class Base : uint8_t { NONE, EMPTY, HOME, PANEL };

  void clear_base_();
  void show_card_(Base base, const knob_ui::CarouselSlide::Card &card, int direction);
  void home_card_(lv_obj_t *card, const Config &config, size_t page_index, bool offline, bool current);
  std::vector<knob_ui::ContainerInfoCard::Item> info_items_(const Config &config, const Page &page) const;
  std::vector<knob_ui::ContainerInfoCard::Item> free_items_(const Config &config, const Page &page) const;
  void panel_card_(lv_obj_t *card, const Config &config, const Page &page, size_t panel_index, const Control *focus,
                   bool offline, bool current);
  knob_ui::PanelItem panel_item_(const Control &control, int hue) const;
  const char *control_glyph_(const Control &control) const;
  void open_overlay_(bool to_edge);
  void refresh_date_(const Control &control);

  knob_ui::Canvas &canvas_;
  lv_obj_t *screen_{nullptr};
  lv_obj_t *root_{nullptr};
  lv_obj_t *below_{nullptr};  ///< everything that a full-screen UI covers
  lv_obj_t *base_{nullptr};

  // Home and panels: cards that slide sideways. What is outside of the cards does not slide.
  Base shown_{Base::NONE};
  std::unique_ptr<knob_ui::CarouselSlide> slide_;
  std::unique_ptr<knob_ui::RingBottomButton> button_;
  std::unique_ptr<knob_ui::RingPage> pages_;
  // The current card, for new values. Without a connection there are none.
  const Page *info_page_{nullptr};
  const Config *info_config_{nullptr};
  std::unique_ptr<knob_ui::ContainerInfoCard> info_;
  std::vector<const Control *> controls_;
  std::vector<knob_ui::PanelItem> items_;
  std::unique_ptr<knob_ui::PanelLayout> layout_;

  knob_ui::ContainerShade shade_;
  int shade_current_{0};

  // The time that is left, over the cards of Home
  lv_obj_t *timer_layer_{nullptr}, *timer_arc_, *timer_text_;
  std::string timer_left_;
  int timer_hue_{0};

  ReadingCard reading_;

  // The parts of the full-screen UI. They belong to it; the ones that it does not have are nullptr.
  knob_ui::ContainerOverlay overlay_;
  struct View {
    const Control *control{nullptr};
    int hue{0};
    bool held{false};
    knob_ui::RingLevel *level{nullptr};
    knob_ui::RingSpectrum *spectrum{nullptr};
    knob_ui::RingSpinDirection *spin{nullptr};
    knob_ui::RingTrigger *trigger{nullptr};
    knob_ui::RingTicks *ticks{nullptr};
    knob_ui::RingPage *pages{nullptr};
    knob_ui::MiddleOptions *options{nullptr};
    int option{0};  ///< the one in the middle
    knob_ui::MiddleFields *fields{nullptr};
    knob_ui::MiddleColor *color{nullptr};
    knob_ui::MiddleValue *value{nullptr};
    lv_obj_t *action{nullptr};  ///< what a tap in the middle does
    knob_ui::MiddleIcon *icon{nullptr};
    knob_ui::MiddleCheck *check{nullptr};
    std::string title;
  } view_;
};

}  // namespace esphome::knob_remote
