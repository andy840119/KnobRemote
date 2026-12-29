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
#include "home_assistant.h"
#include "screens.h"

#include "esphome/components/knob_ui/glide.h"
#include "esphome/core/defines.h"

#ifdef USE_TIME
#include "esphome/components/time/real_time_clock.h"
#endif

namespace esphome::knob_remote {

/// The remote control: pages, panels and controls from the settings, connected to Home Assistant, and the tools in the
/// pull-down shade. It decides what a gesture or a turn of the knob does, as described in spec/device/interaction.md
/// and spec/device/controls.md. Screens shows it.
class Remote final : public GestureListener {
 public:
  Remote(knob_ui::Canvas &canvas, Backlight &backlight) : backlight_(backlight), screens_(canvas) {}

  void set_steps_per_turn(int steps) { this->steps_per_turn_ = steps; }
  /// Called with true for the longer vibration at the end of a list. Without it, there is no vibration.
  void set_on_vibrate(std::function<void(bool strong)> callback) { this->on_vibrate_ = std::move(callback); }
  /// Plays a short sound. Without it, there is no speaker.
  void set_on_sound(std::function<void()> callback) { this->on_sound_ = std::move(callback); }
  /// Called with the settings when they change, for the web page
  void set_on_config(std::function<void(const std::string &json)> callback) { this->on_config_ = std::move(callback); }
  /// Without it, the shade does not show the battery
  void set_battery(const Battery *battery) { this->battery_ = battery; }
  bool has_battery() const { return this->battery_ != nullptr; }
#ifdef USE_TIME
  void set_time(time::RealTimeClock *time) { this->time_ = time; }
#endif

  /// Loads the settings and shows the first page
  void setup(lv_obj_t *screen);
  void loop(uint32_t now);
  void dump_config();

  /// New settings from the web page. They are saved and used when there is no error.
  std::vector<ConfigError> apply_config(const std::string &json);
  const Config &config() const { return *this->config_; }
  bool is_connected() const { return this->connected_; }

  /// A test or the preview has the screen and the input until resume(). The connection and the countdown go on.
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
  void on_press_swipe(Direction direction) override;
  bool can_press_swipe() override;
  bool moves_in_hold() override;
  bool on_drag_start(Direction direction) override;
  void on_drag(int moved) override;
  void on_drag_end(float speed) override;

 protected:
  enum class Overlay : uint8_t {
    NONE,
    OPEN,   ///< opened by a tap: stays until OK, Apply or Back
    HOLD,   ///< closes when the finger leaves the screen
    TURN,   ///< opened by turning the knob: closes by itself
    FLASH,  ///< only feedback: gestures go to the screen below
    COUNTDOWN,
    TIME_IS_UP,  ///< until any input
  };

  /// What follows the finger
  enum class Drag : uint8_t { NONE, PAGES, PANELS, SHADE, SHADE_ITEMS, OPTIONS, DAYS };

  // Settings
  void use_config_(std::unique_ptr<Config> config);
  void subscribe_all_();
  void on_state_(const std::string &entity, const std::string &attribute);
  void read_state_(Control &control);
  void read_value_(Control &control, const std::string *state);
  void read_moment_(Control &control, const std::string *state);
  void read_only_(Control &control, const std::string *state);
  /// Asks for the forecasts that are old, and counts the time since an event
  void loop_read_only_(uint32_t now);
  template<typename F> void each_control_(F &&f);

  // Screens
  /// direction: 1 slides to the next info card, -1 to the previous one
  void show_base_(int direction = 0);
  Page *page_() const;
  Panel *panel_() const;
  Control *control_at_(int x, int y) const;
  /// Seconds since 1970, or 0 when it is not known
  int64_t now_() const;
  bool on_home_() const { return this->panel_index_ < 0; }
  void open_overlay_(Control *control, Overlay mode);
  void close_overlay_();
  void keep_open_(uint32_t ms) { this->close_at_ = millis() + ms; }

  // Actions
  void adjust_(Control *control, int steps);
  void adjust_value_(Control *control, int steps);
  void adjust_moment_(Control *control, int steps);
  bool change_day_(Control *control, int steps);
  void change_field_(Control *control, int steps);
  /// The number of a date at this px. Returns false when there is none.
  bool select_field_(int x, int y);
  void activate_(Control *control);
  void run_button_(Control *control);
  void run_step_(Control *control, bool up);
  void switch_(Control *control, bool on);
  void send_(Control *control);
  void send_value_(Control *control);
  void send_moment_(Control *control);
  void flush_values_();
  void discard_draft_(Control *control);
  bool change_page_(int steps);
  bool change_panel_(int steps);
  void change_focus_(int steps);
  void go_home_();
  void vibrate_(bool strong);
  bool at_limit_(int steps);

  // Settings and tools: they also work without Home Assistant and without any page
  enum ShadeRow : int { ROW_BRIGHTNESS, ROW_COUNTDOWN, ROW_SOUND };
  Shade shade_state_() const;
  void show_drag_(float moved);
  void open_shade_();
  void close_shade_();
  bool change_shade_item_(int steps);
  void enter_shade_item_();
  void change_brightness_();
  void save_brightness_();
  void save_(const std::string &json);
  /// The one of the day or of the night, whichever it is now
  uint8_t &brightness_() const;
  bool find_night_() const;
  void loop_night_(uint32_t now);
  void use_time_zone_();
  void play_sound_();
  void loop_countdown_(uint32_t now);
  void toggle_countdown_();
  void stop_alert_();

  // Screen on and off
  bool wake_();

  Backlight &backlight_;
  Screens screens_;
  HomeAssistant ha_;
  GestureRecognizer gestures_{this};
  std::function<void(bool strong)> on_vibrate_;
  std::function<void()> on_sound_;
  std::function<void(const std::string &json)> on_config_;
  const Battery *battery_{nullptr};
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
  struct Forecast {
    std::vector<WeatherDay> days;
    uint32_t asked_at{0};
  };
  std::map<std::string, Forecast> forecasts_;  ///< by entity
  uint32_t read_only_at_{0};
  std::string json_;  ///< the same, as it is saved
  size_t page_index_{0};
  int panel_index_{-1};      ///< -1: Home
  Control *focus_{nullptr};  ///< in Normal UX the main control, in Knob UX the current one

  Overlay overlay_{Overlay::NONE};
  Control *overlay_control_{nullptr};
  bool turned_{false};      ///< the knob moved since the overlay opened
  bool button_ran_{false};  ///< one run for each hold
  bool pending_on_{false};  ///< Switch while held
  int limit_{0};            ///< the end that was already signalled: 1, -1, or 0 for none

  Drag drag_{Drag::NONE};
  bool drag_opens_{false};  ///< the shade was closed before the drag
  float drag_moved_{0};     ///< by the finger, in design px
  knob_ui::Glide drag_glide_{[this](float moved) { this->show_drag_(moved); }};  ///< by the screen

  bool shade_open_{false};
  int shade_row_{ROW_BRIGHTNESS};
  uint32_t shade_shown_at_{0};
  Control brightness_control_;  ///< the brightness uses the same screen as a Slider
  Countdown countdown_;
  uint32_t countdown_shown_{0};  ///< seconds left on the screen
  uint32_t alerted_at_{0};

  uint32_t close_at_{0};
  uint32_t last_turn_{0};
  uint32_t last_input_{0};
  uint32_t ignore_turns_until_{0};
  bool screen_on_{true};
  bool connected_{false};
  bool paused_{false};
};

}  // namespace esphome::knob_remote
