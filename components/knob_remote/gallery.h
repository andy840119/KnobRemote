#pragma once

#include <cstdint>
#include <deque>
#include <functional>
#include <string>
#include <vector>

#include "backlight.h"
#include "frame.h"
#include "gesture.h"

#include "esphome/components/knob_ui/container.h"
#include "esphome/components/knob_ui/middle.h"
#include "esphome/components/knob_ui/panel.h"
#include "esphome/components/knob_ui/ring.h"
#include "esphome/components/knob_ui/ring_bottom.h"

namespace esphome::knob_remote {

/// The preview of the UI library: shows parts of it on the device with values from the web page, and reacts to the knob
/// and the touches like a real screen. No device at home is involved. It is also an example of how to use the library.
class Gallery final : public GestureListener {
 public:
  Gallery(knob_ui::Canvas &canvas, Backlight &backlight) : canvas_(canvas), backlight_(backlight), overlay_(canvas) {}

  void setup(lv_obj_t *screen);
  /// Called before the preview opens, to end what it covers
  void set_on_open(std::function<void()> on_open) { this->on_open_ = std::move(on_open); }
  void set_steps_per_turn(int steps) { this->steps_per_turn_ = steps; }
  bool is_active() const { return this->active_; }
  /// Returns true when there is a new answer for the web page
  bool loop(uint32_t now);
  std::string to_json(const Frame &frame) const;
  /// JSON with any of the values in to_json(). "active" opens and closes the preview. "do" operates it like a hand on
  /// the device: turn_left, turn_right, tap_middle, tap_button, and enter and leave for the animations.
  void on_command(const std::string &json);

  void turned(int steps);
  void touched(int x, int y, uint32_t now) { this->gestures_.touch(x, y, now); }
  void released() { this->gestures_.release(); }

  // GestureListener
  void on_tap(int x, int y) override;
  void on_hold(int x, int y) override;
  void on_hold_release() override;
  void on_swipe(Direction direction) override;
  void on_press_swipe(Direction direction) override;
  bool can_press_swipe() override { return false; }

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
  };
  enum class Middle : uint8_t { NONE, VALUE, ICON, SWITCH, PLUS_MINUS, STATUS, READING };
  enum class Button : uint8_t { NONE, TEXT, ICON };
  enum class Panel : uint8_t { NONE, FEW, MANY, COLORS, CENTER };  ///< NONE: a full-screen UI
  enum class Ux : uint8_t { NORMAL, KNOB };  ///< of a panel, see spec/device/interaction.md
  static constexpr int LIGHTS = 12;
  static constexpr int PAGES = 5;  ///< of ring-page

  void open_(bool with_animation);
  void leave_();
  void refresh_();
  std::string number_() const;
  void refresh_reading_();
  void step_level_(int steps);
  static void set_level_(knob_ui::PanelItem &item, float level);
  knob_ui::PanelItem shown_item_(size_t index) const;
  void turn_panel_(int steps);
  void tap_part_(knob_ui::OverlayPart part);
  void tap_item_(int index);
  void open_panel_();
  void operate_(const std::string &operation);
  void report_(const char *kind, const char *detail, int value = 0);

  knob_ui::Canvas &canvas_;
  Backlight &backlight_;
  knob_ui::ContainerOverlay overlay_;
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
  Panel panel_{Panel::NONE};
  int hue_{knob_ui::style::HUE_LIGHT};
  int level_{600}, applied_{600};  ///< 0 to 1000. `applied_` is from before the change when `check_` is on.
  bool check_{false};              ///< a change only counts after a tap in the middle
  bool on_{false};                 ///< the switch is on, or the time runs
  int page_{0};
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
  knob_ui::MiddleValue *middle_value_{nullptr};
  knob_ui::MiddleReading *middle_reading_{nullptr};
  knob_ui::MiddleIcon *middle_icon_{nullptr};
  knob_ui::MiddleStatus *middle_status_{nullptr};
  knob_ui::RingBottomButton *bottom_{nullptr};
  knob_ui::MiddleCheck *middle_check_{nullptr};
  uint32_t reopen_at_{0}, trigger_at_{0}, second_at_{0};  // 0: not waiting

  std::vector<knob_ui::PanelItem> items_;
  std::unique_ptr<knob_ui::PanelLayout> layout_;
  std::unique_ptr<knob_ui::RingBottomButton> panel_button_;
  std::unique_ptr<knob_ui::RingPage> panel_pages_;
  int focus_{0};  ///< the current control in Knob UX

  struct Event {
    uint32_t id, at;
    const char *kind, *detail;
    int value;
  };
  std::deque<Event> events_;
  uint32_t last_event_{0};
};

}  // namespace esphome::knob_remote
