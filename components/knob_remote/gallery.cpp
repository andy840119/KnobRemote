#include "gallery.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iterator>

#include "esphome/components/json/json_util.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome::knob_remote {

using namespace knob_ui;

static const char *const TAG = "knob_remote.gallery";

// The names for the web page, in the order of the enums
static constexpr const char *RINGS[] = {"none",     "level",  "progress", "spectrum", "spin_direction",
                                        "trigger",  "alert",  "waiting",  "page",     "progress_whole",
                                        "rotation", "meters", "lights"};
static constexpr const char *UX[] = {"normal", "knob"};
static constexpr const char *MIDDLES[] = {"none", "value", "icon", "switch", "plus_minus", "status", "reading"};
static constexpr const char *BUTTONS[] = {"none", "text", "icon"};
static constexpr const char *PANELS[] = {"none", "few", "many", "colors", "center"};
static constexpr const char *LINES[] = {"thick", "thin", "none"};
static constexpr const char *MIDDLE_COLORS[] = {"by_value", "fixed", "black"};
static constexpr const char *SWIPES[] = {"left", "right", "up", "down"};  // as Direction

static constexpr int STEP = 50;                 ///< of the level for one step of the knob: 5 %
static constexpr int DURATION_S = 60;           ///< of ring-progress
static constexpr uint32_t REOPEN_MS = 900;      ///< after a tap on the button, so that both animations are seen
static constexpr uint32_t TRIGGER_MS = 700;     ///< until the next step runs ring-trigger again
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
      this->level_ = std::max(0, this->level_ - 1000 / DURATION_S);
      if (this->level_ < 1000 / DURATION_S) {
        this->level_ = 0;
        this->on_ = false;
        this->report_("time_is_up", "");
      }
      this->refresh_();
    }
  }
  const bool changed = this->changed_;
  this->changed_ = false;
  return changed;
}

void Gallery::report_(const char *kind, const char *detail, int value) {
  this->events_.push_back({++this->last_event_, millis(), kind, detail, value});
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
  doc["panel"] = KEY(PANELS, this->panel_);
  doc["ux"] = KEY(UX, this->ux_);
  doc["check"] = this->check_;
  doc["hue"] = this->hue_;
  doc["level"] = this->level_ / 10;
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

void Gallery::on_command(const std::string &json) {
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
    build = this->active_;
    if (this->active_) {
      this->on_open_();
      this->old_brightness_ = this->backlight_.get();
      if (this->brightness_ != 0)
        this->backlight_.set(this->brightness_);
    } else {
      this->backlight_.set(this->old_brightness_);
    }
  }
  if (this->active_ && doc["brightness"].is<int>()) {
    this->backlight_.set(doc["brightness"].as<int>());
    this->brightness_ = this->backlight_.get();
  }
  // Other parts, which come in like a new screen
  if (choose(doc["ring"], RINGS, this->ring_)) {
    build = true;
    this->position_ = this->left_ = this->right_ = 0;
  }
  build |= choose(doc["middle"], MIDDLES, this->middle_);
  build |= choose(doc["button"], BUTTONS, this->button_);
  if (choose(doc["panel"], PANELS, this->panel_)) {
    build = true;
    this->items_.clear();
    this->focus_ = 0;
  }
  update |= choose(doc["ux"], UX, this->ux_);
  if (doc["check"].is<bool>()) {
    this->check_ = doc["check"].as<bool>();
    build = true;
  }
  // Other values
  if (doc["hue"].is<int>()) {
    this->hue_ = std::clamp(doc["hue"].as<int>(), HUE_NONE, 360);
    update = true;
  }
  if (doc["level"].is<int>()) {
    this->level_ = std::clamp(doc["level"].as<int>(), 0, 100) * 10;
    if (!this->check_ || build)
      this->applied_ = this->level_;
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
    this->reopen_at_ = this->trigger_at_ = 0;
    return;
  }
  if (build) {
    this->open_(true);
  } else if (update) {
    // The colours and the style belong to the parts from the start, so they are made again, but without the animation
    this->open_(false);
  }
  if (doc["do"].is<const char *>())
    this->operate_(doc["do"].as<const char *>());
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
  }
}

// ---------------- Full-screen UI ----------------

void Gallery::open_(bool with_animation) {
  this->reopen_at_ = this->trigger_at_ = 0;
  this->ring_level_ = nullptr;
  this->ring_progress_ = nullptr;
  this->ring_spectrum_ = nullptr;
  this->ring_spin_ = nullptr;
  this->ring_trigger_ = nullptr;
  this->ring_page_ = nullptr;
  this->ring_rotation_ = nullptr;
  this->ring_meters_ = nullptr;
  this->ring_lights_ = nullptr;
  this->middle_value_ = nullptr;
  this->middle_reading_ = nullptr;
  this->middle_icon_ = nullptr;
  this->middle_status_ = nullptr;
  this->bottom_ = nullptr;
  this->middle_check_ = nullptr;
  this->open_panel_();
  if (this->panel_ != Panel::NONE) {
    this->overlay_.close();
    return;
  }

  const bool beside_ring = this->ring_ == Ring::LEVEL || this->ring_ == Ring::PROGRESS ||
                           this->ring_ == Ring::SPECTRUM || this->ring_ == Ring::SPIN_DIRECTION ||
                           this->ring_ == Ring::PROGRESS_WHOLE || this->ring_ == Ring::ROTATION ||
                           this->ring_ == Ring::METERS;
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
      this->ring_page_ = this->overlay_.add<RingPage>(RingPage::Size::LARGE, RingPage::Side::TOP);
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
  }
  if (this->button_ != Button::NONE)
    this->bottom_ = this->overlay_.add<RingBottomButton>();
  if (this->check_)
    this->middle_check_ = this->overlay_.add<MiddleCheck>();
  this->refresh_();
  if (with_animation) {
    this->overlay_.enter();
  } else {
    this->overlay_.show();
  }
}

/// Closes it and opens it again a moment later
void Gallery::leave_() {
  if (this->panel_ != Panel::NONE || this->reopen_at_ != 0)
    return;
  this->overlay_.close();
  this->trigger_at_ = 0;
  this->reopen_at_ = std::max<uint32_t>(millis(), 1);
}

/// The number that fits to the ring
std::string Gallery::number_() const {
  char text[16];
  if (this->ring_ == Ring::SPECTRUM) {
    snprintf(text, sizeof(text), "%ld", std::lround((2200 + 4.3f * this->level_) / 100) * 100);
  } else if (this->ring_ == Ring::PROGRESS) {
    const int seconds = std::lround(this->level_ * DURATION_S / 1000.0f);
    snprintf(text, sizeof(text), "%d:%02d", seconds / 60, seconds % 60);
  } else {
    snprintf(text, sizeof(text), "%d", this->level_ / 10);
  }
  return text;
}

/// Gives the parts their values. They are not made again, so this can run for every step of the knob.
void Gallery::refresh_() {
  this->changed_ = true;
  if (!this->overlay_.is_open())
    return;
  const float level = this->level_ / 1000.0f;
  const bool waiting = this->check_ && this->level_ != this->applied_;
  const float before = waiting ? this->applied_ / 1000.0f : NAN;
  const bool filled = this->middle_ == Middle::SWITCH && this->on_;
  const char *glyph = this->canvas_.glyph(this->icon_);

  ContainerOverlay::Tone tone{.hue = this->hue_, .filled = filled};
  if (this->ring_level_ != nullptr) {
    tone.brightness = level;
    this->ring_level_->set(level, before);
  }
  if (this->ring_spectrum_ != nullptr) {
    tone.temperature = level;
    this->ring_spectrum_->set(level, before);
  }
  if (this->ring_progress_ != nullptr)
    this->ring_progress_->set(level);
  if (this->ring_trigger_ != nullptr)
    this->ring_trigger_->set_waiting(this->trigger_at_ == 0 && !filled);
  if (this->ring_page_ != nullptr)
    this->ring_page_->set(PAGES, this->page_);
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
    value.right = "右 " + std::to_string(std::lround(this->level_ * RIGHT_METER / 10));
  }
  this->middle_reading_->set(value);
}

// ---------------- Input ----------------

void Gallery::turned(int steps) {
  if (steps == 0)
    return;
  this->gestures_.knob_turned();
  this->report_("turn", steps > 0 ? "right" : "left", std::abs(steps));
  if (this->panel_ != Panel::NONE) {
    this->turn_panel_(steps);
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
  switch (this->ring_) {
    case Ring::LEVEL:
    case Ring::SPECTRUM:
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
    case Ring::PAGE: {
      const int page = std::clamp(this->page_ + steps, 0, PAGES - 1);
      if (page != this->page_ + steps)
        this->report_("limit", steps > 0 ? "right" : "left");
      this->page_ = page;
      this->ring_page_->set(PAGES, page);
      if (page == 0 || page == PAGES - 1)
        this->ring_page_->flash_limit();
      break;
    }
    default:
      break;  // the knob does nothing here
  }
}

void Gallery::step_level_(int steps) {
  const int wanted = this->level_ + steps * STEP;
  this->level_ = std::clamp(wanted, 0, 1000);
  if (!this->check_)
    this->applied_ = this->level_;
  this->refresh_();
  if (wanted == this->level_)
    return;
  this->report_("limit", steps > 0 ? "right" : "left");
  if (this->ring_level_ != nullptr)
    this->ring_level_->flash_limit();
  if (this->ring_spectrum_ != nullptr)
    this->ring_spectrum_->flash_limit();
}

void Gallery::on_tap(int x, int y) {
  if (this->panel_ != Panel::NONE) {
    const int index = PanelLayout::item_at(this->canvas_, this->items_, x, y);
    // In Knob UX, a tap anywhere is for the current control
    this->tap_item_(this->ux_ == Ux::KNOB && index != PanelLayout::BUTTON ? this->focus_ : index);
  } else if (this->overlay_.is_open()) {
    this->tap_part_(this->overlay_.part_at(x, y));
  }
}

void Gallery::tap_part_(OverlayPart part) {
  this->report_("tap", part == OverlayPart::MIDDLE ? "middle" : part == OverlayPart::BUTTON ? "button" : "outside");
  if (part == OverlayPart::BUTTON && this->button_ == Button::ICON) {
    this->on_ = !this->on_;
    if (this->on_ && this->level_ == 0)
      this->level_ = 1000;
    this->second_at_ = millis();
    this->refresh_();
  } else if (part == OverlayPart::BUTTON) {
    this->level_ = this->applied_;  // what was not applied is lost
    this->leave_();
  } else if (part == OverlayPart::MIDDLE && this->check_ && this->level_ != this->applied_) {
    this->applied_ = this->level_;
    this->refresh_();
    this->report_("apply", "", this->level_ / 10);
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
void Gallery::on_swipe(Direction direction) { this->report_("swipe", KEY(SWIPES, direction)); }
void Gallery::on_press_swipe(Direction direction) { this->report_("press_swipe", KEY(SWIPES, direction)); }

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

PanelItem Gallery::shown_item_(size_t index) const {
  PanelItem item = this->items_[index];
  item.focused = this->ux_ == Ux::KNOB && static_cast<int>(index) == this->focus_;
  if (item.hue == OWN_HUE)
    item.hue = this->hue_;
  return item;
}

void Gallery::open_panel_() {
  this->layout_ = nullptr;
  this->panel_button_ = nullptr;
  this->panel_pages_ = nullptr;
  lv_obj_clean(this->panel_layer_);
  if (this->panel_ == Panel::NONE)
    return;
  if (this->items_.empty())
    this->items_ = example_items(this->canvas_, static_cast<int>(this->panel_));
  std::vector<PanelItem> items;
  for (size_t i = 0; i < this->items_.size(); i++)
    items.push_back(this->shown_item_(i));
  this->layout_ = std::make_unique<PanelLayout>(this->canvas_, this->panel_layer_, items);
  this->panel_button_ = std::make_unique<RingBottomButton>(this->canvas_, this->panel_layer_, this->canvas_.panel_look());
  this->panel_button_->set(
      {.icon = this->canvas_.glyph("home-variant"), .icon_size = 32, .icon_y = 135, .dark = true});
  this->panel_pages_ =
      std::make_unique<RingPage>(this->canvas_, this->panel_layer_, RingPage::Size::BUTTON, RingPage::Side::BOTTOM);
  this->panel_pages_->set(static_cast<int>(std::size(PANELS)) - 1, static_cast<int>(this->panel_) - 1);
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
      this->layout_->set(i, this->shown_item_(i));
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
    this->panel_ = static_cast<Panel>(static_cast<size_t>(this->panel_) % (std::size(PANELS) - 1) + 1);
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
