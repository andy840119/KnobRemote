#pragma once

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "backlight.h"
#include "battery.h"
#include "config.h"
#include "countdown.h"
#include "gesture.h"
#include "screens.h"
#include "sounds.h"

#include "esphome/components/knob_ui/glide.h"
#include "esphome/core/defines.h"

#ifdef USE_TIME
#include "esphome/components/time/real_time_clock.h"
#endif

namespace esphome::knob_remote {

/// The remote control: Home, which is still empty, and the settings and tools in the pull-down shade. It decides what a
/// gesture or a turn of the knob does, as described in spec/device/interaction.md and spec/device/settings.md. Screens
/// shows it.
class Remote final : public GestureListener {
 public:
  Remote(knob_ui::Canvas &canvas, Backlight &backlight) : backlight_(backlight), screens_(canvas) {}

  void set_steps_per_turn(int steps) { this->steps_per_turn_ = steps; }
  /// Called with true for the longer vibration at the end of a list. Without it, there is no vibration.
  void set_on_vibrate(std::function<void(bool strong)> callback) { this->on_vibrate_ = std::move(callback); }
  /// Plays one of SOUNDS from its start with this volume in %, or stops it with NO_SOUND. Without it, there is no
  /// speaker.
  void set_on_sound(std::function<void(int sound, int volume)> callback) { this->on_sound_ = std::move(callback); }
  /// Called with the settings when they change, for the web page
  void set_on_config(std::function<void(const std::string &json)> callback) { this->on_config_ = std::move(callback); }
  /// Called when the screen turns off or on, before its light changes
  void set_on_screen(std::function<void(bool on)> callback) { this->on_screen_ = std::move(callback); }
  /// Without it, the shade does not show the battery
  void set_battery(Battery *battery) { this->battery_ = battery; }
  Battery *battery() const { return this->battery_; }
#ifdef USE_TIME
  void set_time(time::RealTimeClock *time) { this->time_ = time; }
#endif

  /// Loads the settings and shows Home
  void setup(lv_obj_t *screen);
  void loop(uint32_t now);

  /// New settings from the web page. They are saved and used when there is no error.
  std::vector<ConfigError> apply_config(const std::string &json);
  const Config &config() const { return *this->config_; }

  /// For the web page: opens the pull-down shade at this item, or moves there. What is open above it is closed.
  void show_shade(const std::string &item_id);
  void hide_shade();
  /// Also one that is not in the settings yet
  void try_sound(int sound, int volume) {
    if (this->on_sound_ && this->overlay_ != Overlay::TIME_IS_UP)
      this->on_sound_(volume == 0 ? NO_SOUND : sound, volume);
  }

  /// A test or the preview has the screen and the input until resume(). The timers go on.
  void pause();
  void resume();

  void turned(int steps);
  void touched(int x, int y, uint32_t now);
  void released(uint32_t now) { this->gestures_.release(now); }

  // GestureListener
  void on_tap(int x, int y) override;
  void on_hold(int x, int y) override;
  void on_hold_release() override;
  void on_swipe(Direction direction) override;
  // Nothing on these screens is changed by dragging while pressed
  void on_press_swipe(Direction direction) override {}
  bool can_press_swipe() override { return false; }
  bool on_drag_start(Direction direction) override;
  void on_drag(int moved) override;
  void on_drag_end(float speed) override;

 protected:
  enum class Overlay : uint8_t {
    NONE,
    OPEN,  ///< a setting, see overlay_control_
    COUNTDOWN,
    ADDRESS,     ///< of the web page
    TIME_IS_UP,  ///< until any input
  };

  /// What follows the finger
  enum class Drag : uint8_t { NONE, SHADE, SHADE_ITEMS, OPTIONS };

  // Settings
  void use_config_(std::unique_ptr<Config> config);

  // Full-screen UI of a setting
  void open_overlay_(Control *control);
  void close_overlay_();
  /// The user closes it: what was opened from the list of settings goes back there
  void leave_overlay_();
  void adjust_(Control *control, int steps);
  void vibrate_(bool strong);
  bool at_limit_(int steps);

  // Settings and tools
  using Kind = ShadeItem::Kind;
  void find_shade_items_();
  /// The device has what this setting is for
  bool has_setting_(Kind kind) const;
  /// "80%", or nothing for the ones without a value
  std::string setting_text_(Kind kind) const;
  Shade shade_state_() const;
  void show_drag_(float moved);
  void open_shade_();
  /// Down on a full-screen UI: closes it like Back, for the shade
  bool can_leave_for_shade_() const;
  void close_shade_();
  bool change_shade_item_(int steps);
  void enter_shade_item_();
  void enter_setting_(Kind kind);
  void show_menu_();
  std::vector<std::string> menu_texts_() const;
  /// It has no screen of its own
  void toggle_vibration_();
  void show_address_();
  std::string address_() const;
  bool on_battery_() const;
  /// The one of the battery or the other one, whichever is used now
  bool uses_battery_timeout_() const { return this->on_battery_() && this->config_->battery_timeout_s >= 0; }
  uint32_t timeout_s_() const {
    return this->uses_battery_timeout_() ? this->config_->battery_timeout_s : this->config_->screen_timeout_s;
  }
  void save_timeout_();
  void change_brightness_();
  void save_brightness_();
  void save_(const std::string &json);
  /// The one of the day or of the night, whichever it is now
  uint8_t &brightness_() const;
  bool find_night_() const;
  void loop_night_(uint32_t now);
  void use_time_zone_();
  void play_sound_();
  void change_volume_();
  void save_volume_();
  void loop_timers_(uint32_t now);
  void enter_timer_(const ShadeItem &item);
  void show_timer_(bool enter);
  void refresh_timer_(uint32_t now);
  void toggle_timer_();
  void hold_time_(TimeField field);
  /// Back while the time is chosen, otherwise to Home. The timer goes on.
  void leave_timer_();
  /// The one that ends first, or one that is paused. nullptr without any.
  const ShadeItem *first_timer_() const;
  void show_timer_left_(uint32_t now);
  Countdown &countdown_() { return this->timers_[this->timer_->id].countdown; }
  void stop_alert_();

  // Screen on and off
  bool wake_();

  Backlight &backlight_;
  Screens screens_;
  GestureRecognizer gestures_{this};
  std::function<void(bool strong)> on_vibrate_;
  std::function<void(int sound, int volume)> on_sound_;
  std::function<void(const std::string &json)> on_config_;
  std::function<void(bool on)> on_screen_;
  Battery *battery_{nullptr};
#ifdef USE_TIME
  time::RealTimeClock *time_{nullptr};
#endif
  int steps_per_turn_{30};
  bool is_night_{false};
  uint32_t night_checked_at_{0};
#if defined(USE_TIME) && defined(USE_TIME_TIMEZONE)
  optional<time::ParsedTimezone> home_zone_;  ///< of Home Assistant, or of the YAML before that
#endif

  std::unique_ptr<Config> config_;
  std::string json_;  ///< the same, as it is saved

  Overlay overlay_{Overlay::NONE};
  Control *overlay_control_{nullptr};
  bool turned_{false};      ///< the knob moved since the overlay opened
  int limit_{0};            ///< the end that was already signalled: 1, -1, or 0 for none

  Drag drag_{Drag::NONE};
  bool drag_opens_{false};  ///< the shade was closed before the drag
  float drag_moved_{0};     ///< by the finger, in design px
  knob_ui::Glide drag_glide_{[this](float moved) { this->show_drag_(moved); }};  ///< by the screen

  bool shade_open_{false};
  int shade_row_{0};
  std::vector<const ShadeItem *> shade_items_;  ///< without what this device does not have. Never empty.
  uint32_t shade_shown_at_{0};
  Control brightness_control_;  ///< the brightness uses the same screen as a Slider
  Control volume_control_;      ///< the same for the volume
  uint32_t volume_changed_at_{0};
  bool try_volume_{false};      ///< the sound plays when the knob rests
  Control timeout_control_;     ///< when the screen turns off, like a Select
  Control menu_control_;        ///< all settings, like a Select
  std::vector<Kind> menu_;      ///< its options
  int menu_row_{0};
  bool from_menu_{false};       ///< the full-screen UI is the list of settings, or was opened from it
  struct Timer {
    Countdown countdown;
    uint32_t shown{0};  ///< seconds left on the screen
  };
  std::map<std::string, Timer> timers_;  ///< by the id of their item
  const ShadeItem *timer_{nullptr};      ///< the one on the screen, or the one whose time is up
  TimeField time_field_{TimeField::NONE};  ///< the number that the finger holds
  int added_{0};  ///< seconds that the last turn added to the timer, shown for a moment, or 0
  uint32_t added_at_{0};
  uint32_t alerted_at_{0}, sounded_at_{0};

  uint32_t last_turn_{0};
  uint32_t last_input_{0};
  uint32_t ignore_turns_until_{0};
  bool screen_on_{true};
  bool paused_{false};
};

}  // namespace esphome::knob_remote
