#include "gallery.h"

#include "esphome/components/knob_ui/drag.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <utility>

#include "esphome/components/json/json_util.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome::knob_remote {

using namespace knob_ui;

static const char *const TAG = "knob_remote.gallery";

// The names for the web page, in the order of the enums
static constexpr const char *RINGS[] = {"none",     "level",  "progress", "spectrum", "spin_direction",
                                        "trigger",  "alert",  "waiting",  "page",     "progress_whole",
                                        "rotation", "meters", "lights",   "hues",     "ticks"};
static constexpr const char *RECORDINGS[] = {"none", "running", "done", "failed"};
static constexpr const char *UX[] = {"normal", "knob"};
static constexpr const char *MIDDLES[] = {"none", "value", "icon", "switch", "plus_minus", "status", "reading",
                                          "color", "options", "options_many", "date", "time", "datetime"};
static constexpr const char *BUTTONS[] = {"none", "text", "icon"};
static constexpr const char *VIEWS[] = {"overlay", "few",       "many",    "colors", "center",
                                        "card",    "card_text", "weather", "home",   "shade"};
static constexpr const char *LINES[] = {"thick", "thin", "none"};
static constexpr const char *MIDDLE_COLORS[] = {"by_value", "fixed", "black"};
static constexpr const char *SWIPES[] = {"left", "right", "up", "down"};  // as Direction

static constexpr int STEP = 50;                 ///< of the level for one step of the knob: 5 %
static constexpr int DURATION_S = 60;           ///< of ring-progress
static constexpr uint32_t REOPEN_MS = 900;      ///< after a tap on the button, so that both animations are seen
static constexpr uint32_t TRIGGER_MS = 450;     ///< until the next step runs ring-trigger again
static constexpr size_t MAX_EVENTS = 40;
static constexpr size_t MAX_TEXT = 60;
static constexpr float RIGHT_METER = 0.7f;  ///< the right side of ring-meters shows this share of the level
static constexpr int OWN_HUE = -2;  ///< of an example control: the hue of the web page

static const char *key(const char *const *names, size_t count, size_t index) {
  return index < count ? names[index] : names[0];
}
#define KEY(names, value) key(names, std::size(names), static_cast<size_t>(value))

/// Changes `value` when the name is known
template<typename T, size_t N> static bool choose(JsonVariant json, const char *const (&names)[N], T &value) {
  const char *name = json.as<const char *>();
  for (size_t i = 0; name != nullptr && i < N; i++) {
    if (strcmp(name, names[i]) != 0)
      continue;
    value = static_cast<T>(i);
    return true;
  }
  return false;
}

// ---------------- Setup and loop ----------------

void Gallery::setup(lv_obj_t *screen) {
  this->root_ = this->canvas_.layer(screen);
  lv_obj_set_style_bg_color(this->root_, knob_ui::style::bg(), 0);
  lv_obj_set_style_bg_opa(this->root_, LV_OPA_COVER, 0);
  lv_obj_set_hidden(this->root_, true);
  this->panel_layer_ = this->canvas_.layer(this->root_);
  this->cards_.setup(this->root_);
  this->overlay_.setup(this->root_);
}

bool Gallery::loop(uint32_t now) {
  if (this->active_) {
    this->gestures_.loop(now);
    if (this->reopen_at_ != 0 && now - this->reopen_at_ >= REOPEN_MS)
      this->open_(true);
    if (this->trigger_at_ != 0 && now - this->trigger_at_ >= TRIGGER_MS) {
      this->trigger_at_ = 0;
      this->refresh_();
    }
    if (this->ring_ == Ring::PROGRESS && this->on_ && now - this->second_at_ >= 1000) {
      this->second_at_ = now;
      this->now_.level = std::max(0, this->now_.level - 1000 / DURATION_S);
      if (this->now_.level < 1000 / DURATION_S) {
        this->now_.level = 0;
        this->on_ = false;
        this->report_("time_is_up", "");
      }
      this->refresh_();
    }
  }
  this->changed_ |= this->monitor_.recorder().loop();
  const bool changed = this->changed_;
  this->changed_ = false;
  return changed;
}

void Gallery::report_(const char *kind, const char *detail, int value) {
  this->events_.push_back({++this->last_event_, millis(), kind, detail, value});
  this->monitor_.mark();
  this->monitor_.recorder().add_event(kind, detail, value);
  if (this->events_.size() > MAX_EVENTS)
    this->events_.pop_front();
  this->changed_ = true;
}

// ---------------- Web page ----------------

std::string Gallery::to_json(const Frame &frame) const {
  JsonDocument doc;
  doc["active"] = this->active_;
  doc["ring"] = KEY(RINGS, this->ring_);
  doc["middle"] = KEY(MIDDLES, this->middle_);
  doc["button"] = KEY(BUTTONS, this->button_);
  doc["view"] = KEY(VIEWS, this->view_);
  doc["ux"] = KEY(UX, this->ux_);
  doc["check"] = this->check_;
  doc["hue"] = this->hue_;
  doc["level"] = this->now_.level / 10;
  doc["on"] = this->on_;
  doc["text"] = this->text_;
  doc["icon"] = this->icon_;
  doc["brightness"] = this->backlight_.get();
  JsonObject theme = doc["theme"].to<JsonObject>();
  theme["overlay_lines"] = KEY(LINES, this->canvas_.theme.overlay_lines);
  theme["panel_lines"] = KEY(LINES, this->canvas_.theme.panel_lines);
  theme["middle"] = KEY(MIDDLE_COLORS, this->canvas_.theme.middle);
  if (frame.picture() != nullptr) {
    JsonObject screen = doc["screen"].to<JsonObject>();
    screen["width"] = frame.width();
    screen["height"] = frame.height();
    screen["swapped"] = frame.is_swapped();
    screen["picture"] = frame.sent();  // another number: the screen has changed
  }
  const Monitor::Shown &shown = this->monitor_.shown();
  JsonObject monitor = doc["monitor"].to<JsonObject>();
  monitor["fps"] = shown.fps;
  monitor["chart"] = shown.chart;
  monitor["cpu"] = shown.cpu;
  doc["recording"] = KEY(RECORDINGS, this->monitor_.recorder().state());
  const Monitor::Movement &movement = this->monitor_.movement();
  if (movement.pictures > 0) {
    JsonObject newest = doc["movement"].to<JsonObject>();  // averages, in µs
    newest["pictures"] = movement.pictures;
    newest["longest"] = movement.longest;
    newest["draw"] = movement.draw / movement.pictures;
    newest["send"] = movement.send / movement.pictures;
    newest["wait"] = movement.wait / movement.pictures;
    newest["other"] = movement.other / movement.pictures;
    newest["idle"] = movement.idle / movement.pictures;
  }
  if (this->touch_rate_ > 0)
    doc["touch_rate"] = this->touch_rate_;
  JsonArray events = doc["events"].to<JsonArray>();
  for (const Event &event : this->events_) {
    JsonArray row = events.add<JsonArray>();
    row.add(event.id);
    row.add(event.at);
    row.add(event.kind);
    row.add(event.detail);
    row.add(event.value);
  }
  std::string text;
  serializeJson(doc, text);
  return text;
}

void Gallery::on_command(const std::string &json, const Frame &frame) {
  this->changed_ = true;
  JsonDocument doc;
  if (deserializeJson(doc, json) || !doc.is<JsonObject>()) {
    ESP_LOGW(TAG, "Not a command: %s", json.c_str());
    return;
  }
  bool build = false, update = false;
  if (doc["active"].is<bool>() && doc["active"].as<bool>() != this->active_) {
    this->active_ = doc["active"].as<bool>();
    lv_obj_set_hidden(this->root_, !this->active_);
    this->monitor_.set_active(this->active_);
    build = this->active_;
    if (this->active_) {
      this->on_open_();
      this->old_brightness_ = this->backlight_.get();
      if (this->brightness_ != 0)
        this->backlight_.set(this->brightness_);
    } else {
      this->backlight_.set(this->old_brightness_);
      this->monitor_.recorder().stop();
    }
  }
  if (this->active_ && doc["brightness"].is<int>()) {
    this->backlight_.set(doc["brightness"].as<int>());
    this->brightness_ = this->backlight_.get();
  }
  if (JsonObjectConst wanted = doc["monitor"]; !wanted.isNull()) {
    Monitor::Shown shown = this->monitor_.shown();
    shown.fps = wanted["fps"] | shown.fps;
    shown.chart = shown.fps && (wanted["chart"] | shown.chart);
    shown.cpu = shown.fps && (wanted["cpu"] | shown.cpu);
    this->monitor_.set_shown(shown);
    lv_obj_invalidate(this->root_);  // draws it, or what was below it
  }
  if (doc["record"].is<int>()) {
    Recorder &recorder = this->monitor_.recorder();
    const int seconds = doc["record"].as<int>();
    if (seconds > 0 && this->active_) {
      recorder.start(seconds, frame.refresh_period());
      this->record_shown_();
    } else {
      recorder.stop();
    }
  }
  // Other parts, which come in like a new screen
  if (choose(doc["ring"], RINGS, this->ring_)) {
    build = true;
    this->position_ = this->left_ = this->right_ = 0;
  }
  if (choose(doc["middle"], MIDDLES, this->middle_)) {
    build = true;
    this->now_.page = this->applied_.page = this->has_options_() ? 1 : 0;
    this->field_ = this->middle_ == Middle::DATE ? 1 : 3;  // the month or the hour
  }
  build |= choose(doc["button"], BUTTONS, this->button_);
  if (choose(doc["view"], VIEWS, this->view_)) {
    build = true;
    this->items_.clear();
    this->focus_ = 0;
    this->cards_.reset();
  }
  update |= choose(doc["ux"], UX, this->ux_);
  if (doc["check"].is<bool>()) {
    this->check_ = doc["check"].as<bool>();
    this->applied_ = this->now_;
    build = true;
  }
  // Other values
  if (doc["hue"].is<int>()) {
    this->hue_ = std::clamp(doc["hue"].as<int>(), HUE_NONE, 360);
    update = true;
  }
  if (doc["level"].is<int>()) {
    this->now_.level = std::clamp(doc["level"].as<int>(), 0, 100) * 10;
    if (!this->check_ || build)
      this->applied_.level = this->now_.level;
    update = true;
  }
  if (doc["on"].is<bool>()) {
    this->on_ = doc["on"].as<bool>();
    this->second_at_ = millis();
    update = true;
  }
  if (doc["text"].is<const char *>() && strlen(doc["text"].as<const char *>()) <= MAX_TEXT) {
    this->text_ = doc["text"].as<const char *>();
    update = true;
  }
  if (doc["icon"].is<const char *>() && *this->canvas_.glyph(doc["icon"].as<const char *>()) != '\0') {
    this->icon_ = doc["icon"].as<const char *>();
    update = true;
  }
  update |= choose(doc["theme"]["overlay_lines"], LINES, this->canvas_.theme.overlay_lines);
  update |= choose(doc["theme"]["panel_lines"], LINES, this->canvas_.theme.panel_lines);
  update |= choose(doc["theme"]["middle"], MIDDLE_COLORS, this->canvas_.theme.middle);

  if (!this->active_) {
    this->overlay_.close();  // its animations would go on
    this->cards_.show(GalleryCards::Kind::NONE, this->cards_values_());
    this->reopen_at_ = this->trigger_at_ = 0;
    this->drag_ = Drag::NONE;
    return;
  }
  if (build) {
    this->record_shown_();
    this->open_(true);
  } else if (update) {
    // The colours and the style belong to the parts from the start, so they are made again, but without the animation
    this->open_(false);
  }
  if (doc["do"].is<const char *>())
    this->operate_(doc["do"].as<const char *>());
}

void Gallery::record_shown_() {
  Recorder &recorder = this->monitor_.recorder();
  recorder.add_event("view", KEY(VIEWS, this->view_), 0);
  if (this->view_ == View::OVERLAY) {
    recorder.add_event("ring", KEY(RINGS, this->ring_), 0);
    recorder.add_event("middle", KEY(MIDDLES, this->middle_), 0);
  }
}

void Gallery::operate_(const std::string &operation) {
  if (operation == "turn_left") {
    this->turned(-1);
  } else if (operation == "turn_right") {
    this->turned(1);
  } else if (operation == "tap_middle") {
    this->on_tap(this->canvas_.px(knob_ui::style::C), this->canvas_.px(knob_ui::style::C));
  } else if (operation == "tap_button") {
    this->on_tap(this->canvas_.px(knob_ui::style::C), this->canvas_.px(knob_ui::style::C + 146));
  } else if (operation == "enter") {
    this->open_(true);
  } else if (operation == "leave") {
    this->leave_();
  } else if (operation.starts_with("swipe_")) {
    for (size_t i = 0; i < std::size(SWIPES); i++) {
      if (operation.substr(6) == SWIPES[i])
        this->on_swipe(static_cast<Direction>(i));
    }
  }
}

// ---------------- Full-screen UI ----------------

/// The modes of an air conditioner, or the effects of a light. The colours go by order, "off" has none.
static std::vector<MiddleOptions::Option> example_options(bool many) {
  if (!many)
    return {{"關閉", HUE_NONE}, {"冷氣", 200}, {"除濕", 165}, {"送風", 95}, {"暖氣", 15}};
  static constexpr const char *NAMES[] = {"單色", "呼吸", "彩虹", "火焰", "極光", "海浪",
                                          "星空", "煙火", "燭光", "閃電", "日出", "派對"};
  static constexpr int HUES[] = {200, 165, 95, 15, 280, 45, 330, 240};
  std::vector<MiddleOptions::Option> options;
  for (size_t i = 0; i < std::size(NAMES); i++)
    options.push_back({NAMES[i], HUES[i % std::size(HUES)]});
  return options;
}

int Gallery::page_count_() const {
  if (this->middle_options_ != nullptr)
    return this->middle_options_->options().size();
  return this->ring_ == Ring::TICKS ? TICKS : PAGES;
}

std::vector<int> Gallery::page_hues_() const {
  std::vector<int> hues;
  if (this->middle_options_ != nullptr) {
    for (const auto &option : this->middle_options_->options())
      hues.push_back(option.hue);
  }
  return hues;
}

void Gallery::open_(bool with_animation) {
  this->reopen_at_ = this->trigger_at_ = 0;
  this->drag_ = Drag::NONE;  // what the finger holds is made again
  this->ring_level_ = nullptr;
  this->ring_progress_ = nullptr;
  this->ring_spectrum_ = nullptr;
  this->ring_spin_ = nullptr;
  this->ring_trigger_ = nullptr;
  this->ring_page_ = nullptr;
  this->ring_rotation_ = nullptr;
  this->ring_meters_ = nullptr;
  this->ring_lights_ = nullptr;
  this->ring_ticks_ = nullptr;
  this->middle_value_ = nullptr;
  this->middle_reading_ = nullptr;
  this->middle_icon_ = nullptr;
  this->middle_status_ = nullptr;
  this->middle_color_ = nullptr;
  this->middle_options_ = nullptr;
  this->middle_fields_ = nullptr;
  this->bottom_ = nullptr;
  this->middle_check_ = nullptr;
  if (this->view_ == View::SHADE && !with_animation && this->cards_.is_shade_open()) {
    this->cards_.set_battery(this->cards_values_());
    return;
  }
  this->open_panel_();
  this->cards_.show(this->cards_kind_(), this->cards_values_());
  if (this->view_ == View::SHADE)
    this->cards_.open_shade(this->cards_values_());
  if (this->view_ != View::OVERLAY) {
    this->overlay_.close();
    return;
  }

  const bool beside_ring = this->ring_ == Ring::LEVEL || this->ring_ == Ring::PROGRESS ||
                           this->ring_ == Ring::SPECTRUM || this->ring_ == Ring::SPIN_DIRECTION ||
                           this->ring_ == Ring::PROGRESS_WHOLE || this->ring_ == Ring::ROTATION ||
                           this->ring_ == Ring::METERS || this->ring_ == Ring::HUES || this->ring_ == Ring::TICKS;
  this->overlay_.open(!beside_ring);
  switch (this->ring_) {
    case Ring::NONE:
      break;
    case Ring::LEVEL:
      this->ring_level_ = this->overlay_.add<RingLevel>(this->hue_);
      break;
    case Ring::PROGRESS:
      this->ring_progress_ = this->overlay_.add<RingProgress>(this->hue_);
      break;
    case Ring::SPECTRUM:
      this->ring_spectrum_ = this->overlay_.add<RingSpectrum>();
      break;
    case Ring::SPIN_DIRECTION:
      this->ring_spin_ = this->overlay_.add<RingSpinDirection>(this->hue_);
      break;
    case Ring::TRIGGER:
      this->ring_trigger_ = this->overlay_.add<RingTrigger>(this->hue_);
      break;
    case Ring::ALERT:
      this->overlay_.add<RingAlert>(this->hue_);
      break;
    case Ring::WAITING:
      this->overlay_.add<RingWaiting>(this->hue_);
      break;
    case Ring::PAGE:
      this->ring_page_ = this->overlay_.add<RingPage>(RingPage::Size::LARGE,
                                                    this->has_options_() ? RingPage::Side::RIGHT : RingPage::Side::TOP);
      break;
    case Ring::PROGRESS_WHOLE:
      this->ring_progress_ = this->overlay_.add<RingProgress>(this->hue_, true);
      break;
    case Ring::ROTATION:
      this->ring_rotation_ = this->overlay_.add<RingRotation>(this->hue_);
      break;
    case Ring::METERS:
      this->ring_meters_ = this->overlay_.add<RingMeters>(this->hue_);
      break;
    case Ring::LIGHTS:
      this->ring_lights_ = this->overlay_.add<RingLights>(this->hue_, LIGHTS);
      break;
    case Ring::HUES:
      this->ring_spectrum_ = this->overlay_.add<RingSpectrum>(RingSpectrum::Colors::HUES);
      break;
    case Ring::TICKS:
      this->ring_ticks_ = this->overlay_.add<RingTicks>(this->hue_);
      break;
  }
  switch (this->middle_) {
    case Middle::NONE:
      break;
    case Middle::VALUE:
      this->middle_value_ = this->overlay_.add<MiddleValue>();
      break;
    case Middle::ICON:
      this->middle_icon_ = this->overlay_.add<MiddleIcon>(this->hue_, MiddleIcon::Kind::BUTTON);
      break;
    case Middle::SWITCH:
      this->middle_icon_ = this->overlay_.add<MiddleIcon>(this->hue_, MiddleIcon::Kind::SWITCH);
      break;
    case Middle::PLUS_MINUS:
      this->middle_icon_ = this->overlay_.add<MiddleIcon>(this->hue_, MiddleIcon::Kind::PLUS_MINUS);
      break;
    case Middle::STATUS:
      this->middle_status_ = this->overlay_.add<MiddleStatus>();
      break;
    case Middle::READING:
      this->middle_reading_ = this->overlay_.add<MiddleReading>();
      break;
    case Middle::COLOR:
      this->middle_color_ = this->overlay_.add<MiddleColor>();
      break;
    case Middle::OPTIONS:
    case Middle::OPTIONS_MANY:
      this->middle_options_ = this->overlay_.add<MiddleOptions>(example_options(this->middle_ == Middle::OPTIONS_MANY));
      break;
    case Middle::DATE:
    case Middle::TIME:
    case Middle::DATETIME:
      this->middle_fields_ = this->overlay_.add<MiddleFields>(this->hue_);
      break;
  }
  if (this->button_ != Button::NONE)
    this->bottom_ = this->overlay_.add<RingBottomButton>();
  if (this->check_)
    this->middle_check_ = this->overlay_.add<MiddleCheck>(this->middle_ == Middle::COLOR);
  if (this->middle_options_ != nullptr)
    this->middle_options_->set(this->now_.page);
  if (this->ring_page_ != nullptr)
    this->ring_page_->set(this->page_count_(), this->now_.page, this->page_hues_());
  this->refresh_();
  if (with_animation) {
    this->overlay_.enter();
  } else {
    this->overlay_.show();
  }
}

/// Closes it and opens it again a moment later
void Gallery::leave_() {
  if (this->is_panel_() || this->reopen_at_ != 0)
    return;
  this->drag_ = Drag::NONE;
  this->overlay_.close();
  this->cards_.show(GalleryCards::Kind::NONE, this->cards_values_());
  this->trigger_at_ = 0;
  this->reopen_at_ = std::max<uint32_t>(millis(), 1);
}

/// The number that fits to the ring
std::string Gallery::number_() const {
  char text[16];
  if (this->ring_ == Ring::SPECTRUM) {
    snprintf(text, sizeof(text), "%ld", std::lround((2200 + 4.3f * this->now_.level) / 100) * 100);
  } else if (this->ring_ == Ring::PROGRESS) {
    const int seconds = std::lround(this->now_.level * DURATION_S / 1000.0f);
    snprintf(text, sizeof(text), "%d:%02d", seconds / 60, seconds % 60);
  } else {
    snprintf(text, sizeof(text), "%d", this->now_.level / 10);
  }
  return text;
}

/// Gives the parts their values. They are not made again, so this can run for every step of the knob.
void Gallery::refresh_() {
  this->changed_ = true;
  if (!this->overlay_.is_open())
    return;
  const float level = this->now_.level / 1000.0f;
  const bool waiting = this->check_ && this->now_ != this->applied_;
  const float before = this->check_ && this->now_.level != this->applied_.level ? this->applied_.level / 1000.0f : NAN;
  const bool filled = this->middle_ == Middle::SWITCH && this->on_;
  const char *glyph = this->canvas_.glyph(this->icon_);

  ContainerOverlay::Tone tone{.hue = this->hue_, .filled = filled};
  if (this->ring_level_ != nullptr) {
    tone.brightness = level;
    this->ring_level_->set(level, before);
  }
  if (this->ring_spectrum_ != nullptr) {
    if (this->ring_ == Ring::SPECTRUM)
      tone.temperature = level;
    this->ring_spectrum_->set(level, before);
  }
  if (this->ring_progress_ != nullptr)
    this->ring_progress_->set(level);
  if (this->ring_trigger_ != nullptr)
    this->ring_trigger_->set_waiting(this->trigger_at_ == 0 && !filled);
  if (this->ring_ticks_ != nullptr && !this->has_fields_())
    this->ring_ticks_->set(TICKS, this->now_.page, 6);
  if (this->ring_rotation_ != nullptr)
    this->ring_rotation_->set(360.0f * this->position_ / this->steps_per_turn_);
  if (this->ring_meters_ != nullptr)
    this->ring_meters_->set(level, level * RIGHT_METER);
  for (int i = 0; this->ring_lights_ != nullptr && i < LIGHTS; i++)
    this->ring_lights_->set(i, i == (this->position_ % LIGHTS + LIGHTS) % LIGHTS, Palette(this->hue_).active);
  this->overlay_.set_tone(tone);

  if (this->middle_value_ != nullptr) {
    const char *unit = this->ring_ == Ring::SPECTRUM ? "K" : this->ring_ == Ring::PROGRESS ? "" : "%";
    this->middle_value_->set({.title = this->text_, .value = this->number_(), .unit = unit});
  }
  if (this->middle_reading_ != nullptr)
    this->refresh_reading_();
  if (this->middle_color_ != nullptr)
    this->middle_color_->set(this->text_, color_of_hue(level * 360));
  if (this->middle_fields_ != nullptr)
    this->refresh_fields_();
  if (this->middle_icon_ != nullptr) {
    this->middle_icon_->set({.icon = glyph,
                             .text = this->middle_ != Middle::SWITCH ? this->text_ : this->on_ ? "開啟" : "關閉",
                             .title = this->text_,
                             .hint = this->ring_trigger_ != nullptr ? "轉動執行" : "",
                             .off = this->middle_ == Middle::SWITCH && !this->on_,
                             .filled = filled});
  }
  if (this->middle_status_ != nullptr)
    this->middle_status_->set({.hue = this->hue_, .icon = glyph, .text = this->text_});
  if (this->bottom_ != nullptr) {
    if (this->button_ == Button::ICON) {
      this->bottom_->set({.icon = this->canvas_.glyph(this->on_ ? "pause" : "play"),
                          .filled_hue = this->on_ ? RingBottomButton::NOT_FILLED : this->hue_});
    } else {
      this->bottom_->set({.text = this->check_ ? "返回" : "OK"});
    }
  }
  if (this->middle_check_ != nullptr)
    this->middle_check_->set(waiting);
}

void Gallery::refresh_reading_() {
  MiddleReading::Value value{.title = this->text_, .value = this->number_()};
  if (this->ring_ == Ring::ROTATION) {
    value.value = std::to_string(this->position_);
    value.left = "左 " + std::to_string(this->left_);
    value.right = "右 " + std::to_string(this->right_);
  } else if (this->ring_ == Ring::LIGHTS) {
    value.value = std::to_string((this->position_ % LIGHTS + LIGHTS) % LIGHTS + 1);
  } else if (this->ring_ == Ring::METERS) {
    value.left = "左 " + value.value;
    value.right = "右 " + std::to_string(std::lround(this->now_.level * RIGHT_METER / 10));
  }
  this->middle_reading_->set(value);
}

/// Where a field of Choice is among the parts of all rows. Between two numbers there is a sign.
static int part_of_field(int field, int first, bool has_date) { return (field - first) * 2 - (has_date && field >= 3); }

void Gallery::refresh_fields_() {
  char text[5][8];
  for (size_t i = 0; i < std::size(text); i++)
    snprintf(text[i], sizeof(text[i]), i == 0 ? "%04d" : "%02d", this->now_.fields[i]);
  const std::vector<std::string> date{text[0], "/", text[1], "/", text[2]}, time{text[3], ":", text[4]};
  std::vector<MiddleFields::Row> rows;
  if (this->middle_ == Middle::DATE)
    rows = {{172, 44, date}};
  if (this->middle_ == Middle::TIME)
    rows = {{172, 68, time}};
  if (this->middle_ == Middle::DATETIME)
    rows = {{128, 32, date}, {196, 48, time}};
  const bool only_time = this->middle_ == Middle::TIME;
  this->middle_fields_->set(this->text_, rows, part_of_field(this->field_, only_time ? 3 : 0, !only_time));
  const Range range = this->field_range_();
  if (this->ring_ticks_ != nullptr)
    this->ring_ticks_->set(range.last - range.first + 1, this->now_.fields[this->field_] - range.first, range.major);
}

/// Of the selected number
Gallery::Range Gallery::field_range_() const {
  const int year = this->now_.fields[0], month = this->now_.fields[1];
  static constexpr int DAYS[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
  const int years = year - year % 20;  // the ring shows 20 of them, and starts again with the next ones
  const Range ranges[] = {{years, years + 19, 5},
                          {1, 12, 3},
                          {1, DAYS[month - 1] + (month == 2 && leap), 5},
                          {0, 23, 6},
                          {0, 59, 5}};
  return ranges[this->field_];
}

// ---------------- Input ----------------

void Gallery::touched(int x, int y, uint32_t now) {
  if (this->touches_++ == 0)
    this->touched_since_ = now;
  this->touched_at_ = now;
  this->monitor_.recorder().add_touch(x, y);
  this->gestures_.touch(x, y, now);
}

void Gallery::released(uint32_t now) {
  static constexpr uint32_t ENOUGH = 10;  // reports. Fewer say little about the rate.
  const uint32_t passed = this->touched_at_ - this->touched_since_;
  if (this->touches_ > ENOUGH && passed > 0) {
    this->touch_rate_ = std::lround((this->touches_ - 1) * 1000.0f / passed);
    this->changed_ = true;
  }
  this->touches_ = 0;
  this->gestures_.release(now);
}

void Gallery::turned(int steps) {
  if (steps == 0)
    return;
  this->gestures_.knob_turned();
  this->report_("turn", steps > 0 ? "right" : "left", std::abs(steps));
  if (this->is_panel_()) {
    this->turn_panel_(steps);
    return;
  }
  if (this->view_ != View::OVERLAY) {
    this->turn_cards_(steps);
    return;
  }
  if (!this->overlay_.is_open())
    return;
  if (this->middle_ == Middle::PLUS_MINUS && this->middle_icon_ != nullptr)
    this->middle_icon_->flash(steps > 0);
  if (this->middle_ == Middle::SWITCH && this->on_ != (steps > 0)) {
    this->on_ = steps > 0;
    this->refresh_();
    this->report_("switch", this->on_ ? "on" : "off");
  }
  if (this->has_fields_()) {
    this->step_field_(steps);
    return;
  }
  if (this->has_options_() || this->ring_ == Ring::PAGE || this->ring_ == Ring::TICKS) {
    this->step_page_(steps);
    return;
  }
  switch (this->ring_) {
    case Ring::LEVEL:
    case Ring::SPECTRUM:
    case Ring::HUES:
    case Ring::METERS:
      this->step_level_(steps);
      break;
    case Ring::SPIN_DIRECTION:
      this->ring_spin_->flash(steps > 0);
      break;
    case Ring::TRIGGER:
      if (this->middle_ != Middle::SWITCH && this->trigger_at_ == 0) {
        this->trigger_at_ = std::max<uint32_t>(millis(), 1);
        this->ring_trigger_->play();
        this->report_("run", "");
      }
      break;
    case Ring::ROTATION:
    case Ring::LIGHTS:
      this->position_ += steps;
      (steps > 0 ? this->right_ : this->left_) += std::abs(steps);
      this->refresh_();
      break;
    default:
      break;  // the knob does nothing here
  }
}

void Gallery::step_level_(int steps) {
  const int wanted = this->now_.level + steps * STEP;
  this->now_.level = std::clamp(wanted, 0, 1000);
  if (!this->check_)
    this->applied_ = this->now_;
  this->refresh_();
  if (wanted == this->now_.level)
    return;
  this->report_("limit", steps > 0 ? "right" : "left");
  if (this->ring_level_ != nullptr)
    this->ring_level_->flash_limit();
  if (this->ring_spectrum_ != nullptr)
    this->ring_spectrum_->flash_limit();
}

void Gallery::step_page_(int steps) {
  const int last = this->page_count_() - 1, wanted = this->now_.page + steps;
  this->now_.page = std::clamp(wanted, 0, last);
  if (!this->check_)
    this->applied_ = this->now_;
  if (this->middle_options_ != nullptr)
    this->middle_options_->move_to(this->now_.page);
  if (this->ring_page_ != nullptr)
    this->ring_page_->move_to(this->now_.page);
  this->refresh_();
  if (wanted == this->now_.page)
    return;
  this->report_("limit", steps > 0 ? "right" : "left");
  if (this->ring_page_ != nullptr)
    this->ring_page_->flash_limit();
  if (this->ring_ticks_ != nullptr)
    this->ring_ticks_->flash_limit();
}

void Gallery::step_field_(int steps) {
  const Range range = this->field_range_();
  int &value = this->now_.fields[this->field_];
  const int wanted = value + steps;
  if (this->field_ == 0) {
    value = std::clamp(wanted, 1, 9999);
  } else if (this->field_ >= 3) {
    // The time goes on from the start, and does not change the other number
    const int count = range.last + 1;
    value = (wanted % count + count) % count;
  } else {
    value = std::clamp(wanted, range.first, range.last);
  }
  const bool limit = this->field_ < 3 && wanted != value;
  if (this->field_ < 2) {
    // Another month can be shorter
    const int field = std::exchange(this->field_, 2);
    this->now_.fields[2] = std::min(this->now_.fields[2], this->field_range_().last);
    this->field_ = field;
  }
  if (!this->check_)
    this->applied_ = this->now_;
  this->refresh_();
  this->middle_fields_->turned(steps > 0);
  if (!limit)
    return;
  this->report_("limit", steps > 0 ? "right" : "left");
  if (this->ring_ticks_ != nullptr)
    this->ring_ticks_->flash_limit();
}

void Gallery::select_field_(int x, int y) {
  const int part = this->middle_fields_->field_at(x, y);
  const bool only_time = this->middle_ == Middle::TIME;
  for (int field = only_time ? 3 : 0; field < 5; field++) {
    if (part_of_field(field, only_time ? 3 : 0, !only_time) == part)
      this->field_ = field;
  }
  this->report_("tap", "field", this->field_);
  this->refresh_();
}

void Gallery::on_tap(int x, int y) {
  if (this->is_panel_()) {
    const int index = PanelLayout::item_at(this->canvas_, this->items_, x, y);
    // In Knob UX, a tap anywhere is for the current control
    this->tap_item_(this->ux_ == Ux::KNOB && index != PanelLayout::BUTTON ? this->focus_ : index);
  } else if (this->overlay_.is_open()) {
    const OverlayPart part = this->overlay_.part_at(x, y);
    if (part == OverlayPart::MIDDLE && this->middle_fields_ != nullptr &&
        this->middle_fields_->field_at(x, y) != MiddleFields::NOTHING) {
      this->select_field_(x, y);
      return;
    }
    this->tap_part_(part);
  } else if (this->view_ != View::OVERLAY) {
    this->tap_cards_(x, y);
  }
}

void Gallery::tap_part_(OverlayPart part) {
  this->report_("tap", part == OverlayPart::MIDDLE ? "middle" : part == OverlayPart::BUTTON ? "button" : "outside");
  if (part == OverlayPart::BUTTON && this->button_ == Button::ICON) {
    this->on_ = !this->on_;
    if (this->on_ && this->now_.level == 0)
      this->now_.level = 1000;
    this->second_at_ = millis();
    this->refresh_();
  } else if (part == OverlayPart::BUTTON) {
    this->now_ = this->applied_;  // what was not applied is lost
    this->leave_();
  } else if (part == OverlayPart::MIDDLE && this->check_ && this->now_ != this->applied_) {
    this->applied_ = this->now_;
    this->refresh_();
    // The level only when it is what was chosen
    const bool other = this->has_fields_() || this->has_options_() || this->ring_ == Ring::PAGE || this->ring_ == Ring::TICKS;
    this->report_("apply", "", other ? -1 : this->now_.level / 10);
  } else if (part == OverlayPart::MIDDLE && this->middle_ == Middle::SWITCH) {
    this->on_ = !this->on_;
    this->refresh_();
    this->report_("switch", this->on_ ? "on" : "off");
  } else if (part == OverlayPart::MIDDLE && this->button_ == Button::NONE && this->ring_ == Ring::ALERT) {
    this->leave_();
  }
}

void Gallery::on_hold(int x, int y) { this->report_("hold", ""); }
void Gallery::on_hold_release() { this->report_("hold_release", ""); }
void Gallery::on_swipe(Direction direction) {
  this->report_("swipe", KEY(SWIPES, direction));
  if (this->view_ == View::SHADE) {
    if (direction == Direction::UP)
      this->close_shade_();
    if (direction == Direction::LEFT || direction == Direction::RIGHT)
      this->turn_cards_(direction == Direction::LEFT ? 1 : -1);
  } else if (direction == Direction::LEFT || direction == Direction::RIGHT) {
    const int steps = direction == Direction::LEFT ? 1 : -1;
    if (this->view_ == View::HOME || this->view_ == View::WEATHER)
      this->turn_cards_(steps);
    if (this->is_panel_())
      this->change_panel_(steps);
  } else if (direction == Direction::DOWN && this->view_ == View::HOME) {
    this->view_ = View::SHADE;
    this->cards_.open_shade(this->cards_values_());
  }
}
void Gallery::on_press_swipe(Direction direction) {
  this->report_("press_swipe", KEY(SWIPES, direction));
  if (this->can_press_swipe())
    this->turn_panel_(direction == Direction::RIGHT || direction == Direction::DOWN ? 1 : -1);
}

bool Gallery::on_drag_start(Direction direction) {
  if (this->reopen_at_ != 0)
    return false;
  const bool horizontal = direction == Direction::LEFT || direction == Direction::RIGHT;
  this->drag_opens_ = false;
  if (this->view_ == View::SHADE) {
    if (direction == Direction::DOWN)
      return false;
    this->drag_ = horizontal ? Drag::SHADE_ITEMS : Drag::SHADE;
  } else if (this->view_ == View::HOME && direction == Direction::DOWN) {
    this->view_ = View::SHADE;
    this->cards_.open_shade(this->cards_values_());
    this->drag_ = Drag::SHADE;
    this->drag_opens_ = true;
  } else if (horizontal && (this->view_ == View::HOME || this->view_ == View::WEATHER)) {
    this->drag_ = Drag::CARDS;
  } else if (horizontal && this->is_panel_()) {
    this->drag_ = Drag::PANELS;
  } else if (!horizontal && this->overlay_.is_open() && this->middle_options_ != nullptr) {
    this->drag_ = Drag::OPTIONS;
  } else {
    return false;
  }
  this->drag_moved_ = 0;
  this->drag_glide_.start(0);
  this->drag_direction_ = direction;
  switch (this->drag_) {
    case Drag::CARDS:
      this->cards_.grab();
      break;
    case Drag::PANELS:
      this->panel_slide_->grab();
      break;
    case Drag::OPTIONS:
      this->middle_options_->grab();
      break;
    case Drag::SHADE:
      this->cards_.shade().grab();
      break;
    default:
      this->cards_.shade().grab_items();
      break;
  }
  return true;
}

void Gallery::on_drag(int moved) {
  this->drag_moved_ = static_cast<float>(moved) * knob_ui::style::CANVAS / this->canvas_.px(knob_ui::style::CANVAS);
  this->drag_glide_.to(this->drag_moved_);
}

void Gallery::show_drag_(float moved) {
  switch (this->drag_) {
    case Drag::NONE:
      break;
    case Drag::CARDS:
      this->cards_.drag(moved);
      break;
    case Drag::PANELS:
      this->panel_slide_->drag(moved, [this](int step) { return this->panel_neighbour_(step); });
      break;
    case Drag::OPTIONS:
      this->middle_options_->drag(moved);
      break;
    case Drag::SHADE:
      this->cards_.shade().drag(moved);
      break;
    case Drag::SHADE_ITEMS:
      this->cards_.shade().drag_items(moved);
      break;
  }
}

void Gallery::on_drag_end(float speed) {
  // The next one goes on from where the screen is. Only when it is still on the other side, the finger was too quick.
  if (this->drag_glide_.at() * this->drag_moved_ <= 0) {
    this->drag_glide_.jump(this->drag_moved_);
  } else {
    this->drag_glide_.stop();
  }
  const Drag drag = std::exchange(this->drag_, Drag::NONE);
  if (drag == Drag::NONE)
    return;
  using namespace knob_ui::style;
  const int size = drag == Drag::SHADE         ? SHADE_H
                   : drag == Drag::SHADE_ITEMS ? OPTION_STEP_H
                   : drag == Drag::OPTIONS     ? OPTION_STEP_V
                   : drag == Drag::CARDS       ? SLIDE_STEP
                                               : CANVAS;
  const bool goes = drag_goes(this->drag_moved_, size, speed);
  const int step = this->drag_moved_ < 0 ? 1 : -1;  // to the left and up is the next one
  this->report_("drag", KEY(SWIPES, this->drag_direction_), goes);
  switch (drag) {
    case Drag::CARDS:
      if (!goes || !this->turn_cards_(step))
        this->cards_.release();
      break;
    case Drag::PANELS:
      if (goes) {
        this->change_panel_(step);
      } else {
        this->panel_slide_->release();
      }
      break;
    case Drag::OPTIONS:
      if (goes) {
        this->step_page_(step);  // goes back by itself at the end
      } else {
        this->middle_options_->release();
      }
      break;
    case Drag::SHADE:
      if (goes != this->drag_opens_) {
        this->close_shade_();
      } else {
        this->cards_.shade().release();
      }
      break;
    default:
      if (!goes || !this->turn_cards_(step))
        this->cards_.shade().release_items();
      break;
  }
}

// ---------------- Cards ----------------

GalleryCards::Kind Gallery::cards_kind_() const {
  switch (this->view_) {
    case View::CARD:
      return GalleryCards::Kind::NUMBER;
    case View::CARD_TEXT:
      return GalleryCards::Kind::TEXT;
    case View::WEATHER:
      return GalleryCards::Kind::WEATHER;
    case View::HOME:
    case View::SHADE:
      return GalleryCards::Kind::HOME;
    default:
      return GalleryCards::Kind::NONE;
  }
}

GalleryCards::Values Gallery::cards_values_() const {
  return {this->hue_, this->text_, this->icon_, this->now_.level / 10, this->on_};
}

/// False at the end
bool Gallery::turn_cards_(int steps) {
  if (this->reopen_at_ != 0)
    return true;
  const bool moved = this->view_ == View::SHADE ? this->cards_.move_shade(steps) : this->cards_.move(steps);
  if (!moved)
    this->report_("limit", steps > 0 ? "right" : "left");
  return moved;
}

void Gallery::tap_cards_(int x, int y) {
  if (this->reopen_at_ != 0)
    return;
  if (this->view_ == View::HOME) {
    this->report_("tap", "item", this->cards_.current());
  } else if (this->view_ != View::SHADE) {
    const bool inside = ContainerCard::is_inside(this->canvas_, x, y);
    this->report_("tap", inside ? "middle" : "outside");
    if (!inside)
      this->leave_();
  } else if (const ShadePart part = this->cards_.shade_part_at(x, y); part == ShadePart::OUTSIDE) {
    this->report_("tap", "outside");
    this->close_shade_();
  } else if (part == ShadePart::CURRENT) {
    this->report_("tap", "item", this->cards_.shade_current());
    this->cards_.tap_shade();
  } else {
    this->report_("tap", part == ShadePart::PREVIOUS ? "left" : "right");
    this->turn_cards_(part == ShadePart::PREVIOUS ? -1 : 1);
  }
}

void Gallery::close_shade_() {
  this->cards_.close_shade();
  this->view_ = View::HOME;
}

// ---------------- Panel ----------------

/// Few and many parts, one and several colours, and a panel with only its middle
static std::vector<PanelItem> example_items(const Canvas &canvas, int panel) {
  auto icon = [&](const char *name) { return canvas.glyph(name); };
  switch (panel) {
    case 1:
      return {
          {.width = 100, .hue = OWN_HUE, .icon = icon("brightness-6"), .text = "亮度", .level = 0.8f},
          {.center = true, .hue = OWN_HUE, .icon = icon("lightbulb"), .text = "臥室燈", .on = true},
          {.angle = 260, .width = 100, .hue = OWN_HUE, .icon = icon("thermometer"), .text = "色溫", .level = 0.4f},
          {.angle = 100, .width = 100, .hue = 280, .icon = icon("movie-open"), .text = "電影"},
      };
    case 2: {
      std::vector<PanelItem> items{{.center = true, .hue = OWN_HUE, .icon = icon("power"), .text = "全部"}};
      static constexpr const char *ICONS[] = {"desk", "bed", "ceiling-light", "lamp", "lightbulb-night",
                                              "white-balance-sunny"};
      for (int i = 0; i < 6; i++)
        items.push_back({.angle = std::fmod(235.0f + 50 * i, 360.0f), .width = 50, .hue = OWN_HUE,
                         .icon = icon(ICONS[i]), .on = i == 0 || i == 3});
      return items;
    }
    case 3:
      return {
          {.center = true, .hue = 150, .icon = icon("power-plug"), .text = "插座"},
          {.angle = 240, .hue = 0, .icon = icon("speaker"), .level = 0.3f},
          {.angle = 300, .hue = 230, .icon = icon("water-percent"), .level = 0.55f},
          {.angle = 0, .hue = 25, .icon = icon("coffee"), .plus_minus = true},
          {.angle = 60, .hue = 300, .icon = icon("palette"), .level = 0.8f},
          {.angle = 120, .hue = 180, .icon = icon("television"), .on = true},
      };
    default:
      return {
          {.center = true, .hue = OWN_HUE, .icon = icon("thermometer"), .number = "26", .unit = "°C", .level = 0.7f},
          {.angle = 285, .width = 150, .hue = OWN_HUE, .icon = icon("fan"), .text = "風速", .level = 0.4f},
          {.angle = 75, .width = 150, .hue = HUE_NONE, .disabled = true, .icon = icon("air-conditioner"), .text = "送風"},
      };
  }
}

PanelItem Gallery::shown_item_(PanelItem item, bool focused) const {
  item.focused = focused && this->is_panel_() && this->ux_ == Ux::KNOB;
  if (item.hue == OWN_HUE)
    item.hue = this->hue_;
  return item;
}

CarouselSlide::Card Gallery::panel_card_() {
  auto build = [this](lv_obj_t *card) {
    std::vector<PanelItem> items;
    for (size_t i = 0; i < this->items_.size(); i++)
      items.push_back(this->shown_item_(this->items_[i], static_cast<int>(i) == this->focus_));
    this->layout_ = std::make_unique<PanelLayout>(this->canvas_, card, items);
  };
  return {build, knob_ui::style::bg()};
}

/// The panel that comes into view next to this one. It cannot be operated before it is the current one.
std::optional<CarouselSlide::Card> Gallery::panel_neighbour_(int step) {
  const int panel = static_cast<int>(this->view_) + step;
  if (panel < 1 || panel > PANELS)
    return {};
  auto build = [this, panel](lv_obj_t *card) {
    std::vector<PanelItem> items;
    for (const PanelItem &item : example_items(this->canvas_, panel))
      items.push_back(this->shown_item_(item));
    PanelLayout(this->canvas_, card, items);  // LVGL keeps the objects
  };
  return CarouselSlide::Card{build, knob_ui::style::bg()};
}

/// The panels slide, and the button with its ticks stays
void Gallery::change_panel_(int steps) {
  const int panel = static_cast<int>(this->view_) + steps;
  if (panel < 1 || panel > PANELS) {
    this->report_("limit", steps > 0 ? "right" : "left");
    this->panel_pages_->flash_limit();
    this->panel_slide_->release();
    return;
  }
  this->view_ = static_cast<View>(panel);
  this->items_ = example_items(this->canvas_, panel);
  this->focus_ = 0;
  const CarouselSlide::Card card = this->panel_card_();
  this->panel_slide_->show(card.build, card.color, steps);
  this->panel_pages_->move_to(panel - 1);
  this->changed_ = true;
}

void Gallery::open_panel_() {
  this->panel_slide_ = nullptr;
  this->layout_ = nullptr;
  this->panel_button_ = nullptr;
  this->panel_pages_ = nullptr;
  lv_obj_clean(this->panel_layer_);
  // A card lies over a panel, so that one is there too
  const View panel = this->is_panel_() ? this->view_ : View::FEW;
  if (this->view_ == View::OVERLAY || this->view_ >= View::HOME)
    return;
  if (this->items_.empty())
    this->items_ = example_items(this->canvas_, static_cast<int>(panel));
  this->panel_slide_ = std::make_unique<CarouselSlide>(this->canvas_, this->panel_layer_, CarouselSlide::Kind::PANEL);
  const CarouselSlide::Card card = this->panel_card_();
  this->panel_slide_->show(card.build, card.color, 0);
  this->panel_button_ = std::make_unique<RingBottomButton>(this->canvas_, this->panel_layer_, this->canvas_.panel_look());
  this->panel_button_->set(
      {.icon = this->canvas_.glyph("home-variant"), .icon_size = 32, .icon_y = 135, .dark = true});
  this->panel_pages_ =
      std::make_unique<RingPage>(this->canvas_, this->panel_layer_, RingPage::Size::BUTTON, RingPage::Side::BOTTOM);
  this->panel_pages_->set(PANELS, static_cast<int>(panel) - 1);
  this->changed_ = true;
}

/// In Knob UX, the knob goes from one control to the next, in the order of the list. Otherwise it adjusts the main one,
/// which is the first that it can adjust.
void Gallery::turn_panel_(int steps) {
  if (this->ux_ == Ux::NORMAL) {
    for (size_t i = 0; i < this->items_.size(); i++) {
      if (std::isnan(this->items_[i].level))
        continue;
      set_level_(this->items_[i], this->items_[i].level + steps * STEP / 1000.0f);
      this->layout_->set(i, this->shown_item_(this->items_[i]));
      return;
    }
    return;
  }
  const int count = this->items_.size();
  this->focus_ = ((this->focus_ + steps) % count + count) % count;
  this->open_panel_();
}

void Gallery::set_level_(PanelItem &item, float level) {
  item.level = std::clamp(level, 0.0f, 1.0f);
  if (!item.number.empty())
    item.number = std::to_string(std::lround(16 + 14 * item.level));
}

void Gallery::tap_item_(int index) {
  if (index == PanelLayout::BUTTON) {
    this->report_("tap", "button");
    // The next example, so that the ticks on the button move
    this->view_ = static_cast<View>(static_cast<int>(this->view_) % PANELS + 1);
    this->items_.clear();
    this->focus_ = 0;
    this->open_panel_();
    return;
  }
  this->report_("tap", index == PanelLayout::NOTHING ? "outside" : "item", index);
  if (index == PanelLayout::NOTHING || this->items_[index].disabled)
    return;
  PanelItem &item = this->items_[index];
  if (!std::isnan(item.level)) {
    set_level_(item, item.level > 0.95f ? 0 : item.level + 0.1f);
  } else if (!item.plus_minus) {
    item.on = !item.on;
  }
  this->focus_ = index;
  this->open_panel_();
}

}  // namespace esphome::knob_remote
