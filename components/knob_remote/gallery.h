#pragma once

#include <array>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "backlight.h"
#include "frame.h"
#include "gallery_cards.h"
#include "gesture.h"
#include "monitor.h"

#include "esphome/components/knob_ui/container.h"
#include "esphome/components/knob_ui/glide.h"
#include "esphome/components/knob_ui/middle.h"
#include "esphome/components/knob_ui/middle_fields.h"
#include "esphome/components/knob_ui/middle_options.h"
#include "esphome/components/knob_ui/panel.h"
#include "esphome/components/knob_ui/ring.h"
#include "esphome/components/knob_ui/ring_bottom.h"

namespace esphome::knob_remote {

/// The preview of the UI library: shows parts of it on the device with values from the web page, and reacts to the knob
/// and the touches like a real screen. No device at home is involved. It is also an example of how to use the library.
class Gallery final : public GestureListener {
 public:
  Gallery(knob_ui::Canvas &canvas, Backlight &backlight, Monitor &monitor)
      : canvas_(canvas), backlight_(backlight), monitor_(monitor), overlay_(canvas), cards_(canvas) {}

  void setup(lv_obj_t *screen);
  /// Called before the preview opens, to end what it covers
  void set_on_open(std::function<void()> on_open) { this->on_open_ = std::move(on_open); }
  void set_steps_per_turn(int steps) { this->steps_per_turn_ = steps; }
  bool is_active() const { return this->active_; }
  /// Returns true when there is a new answer for the web page
  bool loop(uint32_t now);
  std::string to_json(const Frame &frame) const;
  /// JSON with any of the values in to_json(). "active" opens and closes the preview. "do" operates it like a hand on
  /// the device: turn_left, turn_right, tap_middle, tap_button, swipe_left, swipe_right, swipe_up, swipe_down, and
  /// enter and leave for the animations.
  void on_command(const std::string &json, const Frame &frame);

  void turned(int steps);
  void touched(int x, int y, uint32_t now);
  void released(uint32_t now);

  // GestureListener
  void on_tap(int x, int y) override;
  void on_hold(int x, int y) override;
  void on_hold_release() override;
  void on_swipe(Direction direction) override;
  void on_press_swipe(Direction direction) override;
  /// Only in Knob UX, where a slow finger moves the white frame. Everywhere else, the screen follows it.
  bool can_press_swipe() override { return this->is_panel_() && this->ux_ == Ux::KNOB; }
  bool on_drag_start(Direction direction) override;
  void on_drag(int moved) override;
  void on_drag_end(float speed) override;

 protected:
  enum class Ring : uint8_t {
    NONE,
    LEVEL,
    PROGRESS,
    SPECTRUM,
    SPIN_DIRECTION,
    TRIGGER,
    ALERT,
    WAITING,
    PAGE,
    PROGRESS_WHOLE,
    ROTATION,
    METERS,
    LIGHTS,
    HUES,
    TICKS,
  };
  enum class Middle : uint8_t { NONE, VALUE, ICON, SWITCH, PLUS_MINUS, STATUS, READING, COLOR, OPTIONS, OPTIONS_MANY, DATE, TIME, DATETIME };
  enum class Button : uint8_t { NONE, TEXT, ICON };
  /// What is on the screen: a full-screen UI, one of four panels, a card over a panel, or Home
  enum class View : uint8_t { OVERLAY, FEW, MANY, COLORS, CENTER, CARD, CARD_TEXT, WEATHER, HOME, SHADE };
  static constexpr int PANELS = 4;
  /// What follows the finger
  enum class Drag : uint8_t { NONE, CARDS, PANELS, OPTIONS, SHADE, SHADE_ITEMS };
  enum class Ux : uint8_t { NORMAL, KNOB };  ///< of a panel, see spec/device/interaction.md
  static constexpr int LIGHTS = 12;
  static constexpr int PAGES = 5, TICKS = 24;  ///< of ring-page and ring-ticks, when the middle has no choices

  /// What a tap in the middle applies, when `check_` is on
  struct Choice {
    int level{600};  ///< 0 to 1000
    int page{0};     ///< of the options, or of the ring
    std::array<int, 5> fields{2026, 12, 31, 7, 30};  ///< year, month, day, hour, minute
    bool operator==(const Choice &) const = default;
  };
  struct Range {
    int first, last;
    int major;  ///< every so many ticks, one is longer
  };

  void open_(bool with_animation);
  void leave_();
  void refresh_();
  std::string number_() const;
  void refresh_reading_();
  bool has_options_() const { return this->middle_ == Middle::OPTIONS || this->middle_ == Middle::OPTIONS_MANY; }
  bool has_fields_() const { return this->middle_ >= Middle::DATE; }
  bool is_panel_() const { return this->view_ >= View::FEW && this->view_ <= View::CENTER; }
  int page_count_() const;
  std::vector<int> page_hues_() const;
  Range field_range_() const;
  void refresh_fields_();
  void step_page_(int steps);
  void step_field_(int steps);
  void select_field_(int x, int y);
  GalleryCards::Kind cards_kind_() const;
  GalleryCards::Values cards_values_() const;
  bool turn_cards_(int steps);
  void tap_cards_(int x, int y);
  void close_shade_();
  void step_level_(int steps);
  void show_drag_(float moved);
  static void set_level_(knob_ui::PanelItem &item, float level);
  knob_ui::PanelItem shown_item_(knob_ui::PanelItem item, bool focused = false) const;
  knob_ui::CarouselSlide::Card panel_card_();
  std::optional<knob_ui::CarouselSlide::Card> panel_neighbour_(int step);
  void change_panel_(int steps);
  void turn_panel_(int steps);
  void tap_part_(knob_ui::OverlayPart part);
  void tap_item_(int index);
  void open_panel_();
  void record_shown_();
  void operate_(const std::string &operation);
  void report_(const char *kind, const char *detail, int value = 0);

  knob_ui::Canvas &canvas_;
  Backlight &backlight_;
  Monitor &monitor_;
  knob_ui::ContainerOverlay overlay_;
  GalleryCards cards_;
  GestureRecognizer gestures_{this};
  lv_obj_t *root_{nullptr}, *panel_layer_{nullptr};
  std::function<void()> on_open_;
  bool active_{false};
  bool changed_{false};

  int brightness_{0};      ///< percent, 0 until the page changes it. Comes back when the preview opens again.
  int old_brightness_{0};  ///< from before the preview, for the tests

  // What is shown. Everything here comes from the web page or changes with the knob.
  Ring ring_{Ring::LEVEL};
  Middle middle_{Middle::VALUE};
  Button button_{Button::TEXT};
  View view_{View::OVERLAY};
  int hue_{knob_ui::style::HUE_LIGHT};
  Choice now_, applied_;           ///< `applied_` is from before the change when `check_` is on
  int field_{0};                   ///< the one that the knob changes, as in Choice
  bool check_{false};              ///< a change only counts after a tap in the middle
  bool on_{false};                 ///< the switch is on, or the time runs
  int steps_per_turn_{30};
  int position_{0}, left_{0}, right_{0};  ///< steps of the knob
  Ux ux_{Ux::NORMAL};
  std::string text_{"亮度"}, icon_{"lightbulb"};

  // The parts on the screen. They belong to the container; the ones that are not shown are nullptr.
  knob_ui::RingLevel *ring_level_{nullptr};
  knob_ui::RingProgress *ring_progress_{nullptr};
  knob_ui::RingSpectrum *ring_spectrum_{nullptr};
  knob_ui::RingSpinDirection *ring_spin_{nullptr};
  knob_ui::RingTrigger *ring_trigger_{nullptr};
  knob_ui::RingPage *ring_page_{nullptr};
  knob_ui::RingRotation *ring_rotation_{nullptr};
  knob_ui::RingMeters *ring_meters_{nullptr};
  knob_ui::RingLights *ring_lights_{nullptr};
  knob_ui::RingTicks *ring_ticks_{nullptr};
  knob_ui::MiddleValue *middle_value_{nullptr};
  knob_ui::MiddleReading *middle_reading_{nullptr};
  knob_ui::MiddleIcon *middle_icon_{nullptr};
  knob_ui::MiddleStatus *middle_status_{nullptr};
  knob_ui::MiddleColor *middle_color_{nullptr};
  knob_ui::MiddleOptions *middle_options_{nullptr};
  knob_ui::MiddleFields *middle_fields_{nullptr};
  knob_ui::RingBottomButton *bottom_{nullptr};
  knob_ui::MiddleCheck *middle_check_{nullptr};
  uint32_t reopen_at_{0}, trigger_at_{0}, second_at_{0};  // 0: not waiting

  std::vector<knob_ui::PanelItem> items_;
  std::unique_ptr<knob_ui::CarouselSlide> panel_slide_;
  std::unique_ptr<knob_ui::PanelLayout> layout_;
  std::unique_ptr<knob_ui::RingBottomButton> panel_button_;
  std::unique_ptr<knob_ui::RingPage> panel_pages_;
  int focus_{0};  ///< the current control in Knob UX

  Drag drag_{Drag::NONE};
  Direction drag_direction_{};
  bool drag_opens_{false};  ///< the shade
  float drag_moved_{0};     ///< by the finger, in design px
  knob_ui::Glide drag_glide_{[this](float moved) { this->show_drag_(moved); }};  ///< by the screen
  uint32_t touches_{0}, touched_at_{0}, touched_since_{0};  ///< reports of the touchscreen while the finger is there
  int touch_rate_{0};  ///< of them in a second, for the last finger. 0: not known

  struct Event {
    uint32_t id, at;
    const char *kind, *detail;
    int value;
  };
  std::deque<Event> events_;
  uint32_t last_event_{0};
};

}  // namespace esphome::knob_remote
