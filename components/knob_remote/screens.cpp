#include "screens.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iterator>

#include "style.h"
#include "texts.h"

namespace esphome::knob_remote {

using namespace knob_ui;
using style::C;

static constexpr int MAX_TIME_TICKS = 60;
/// The colours of the options go by order
static constexpr int OPTION_HUES[] = {200, 165, 95, 15, 280, 45, 330, 240};
static constexpr int TIMER_LEFT_H = 36, TIMER_LEFT_DEG = 32;  ///< the time on Home

std::string format_time(uint32_t ms) {
  const unsigned seconds = (ms + 999) / 1000;
  char text[24];
  if (seconds < 3600) {
    snprintf(text, sizeof(text), "%02u:%02u", seconds / 60, seconds % 60);
  } else {
    snprintf(text, sizeof(text), "%u:%02u:%02u", seconds / 3600, seconds / 60 % 60, seconds % 60);
  }
  return text;
}

// ---------------- Setup ----------------

void Screens::setup(lv_obj_t *screen) {
  this->screen_ = screen;
  this->root_ = this->canvas_.layer(screen);
  this->below_ = this->canvas_.layer(this->root_);
  this->timer_layer_ = this->canvas_.layer(this->below_);
  this->timer_arc_ = this->canvas_.arc(this->timer_layer_, -TIMER_LEFT_DEG, TIMER_LEFT_DEG, style::CANVAS / 2, TIMER_LEFT_H, style::bg());
  this->timer_text_ = this->canvas_.label(this->timer_layer_, this->canvas_.text_s, "", style::text(), C, 20);
  lv_obj_set_hidden(this->timer_layer_, true);
  this->shade_.setup(this->below_);
  this->overlay_.setup(this->root_);
  this->overlay_.set_on_cover([this](bool covered) { lv_obj_set_hidden(this->below_, covered); });
}

void Screens::use_theme(bool light) {
  this->timer_hue_ = HUE_INHERIT;  // the colours are new
  style::light = light;
  lv_obj_set_style_bg_color(this->screen_, style::bg(), 0);  // in the gaps of a full-screen UI
}

// ---------------- Pull-down shade ----------------

void Screens::open_shade(const Shade &shade) {
  this->shade_current_ = shade.current;
  this->shade_.open(shade.items, shade.current);
  this->refresh_shade(shade);
}

void Screens::refresh_shade(const Shade &shade) {
  if (!this->shade_.is_open())
    return;
  this->shade_.set_time(shade.time);
  // Whether it charges is not known on any board so far
  const IndicatorBattery::Value battery{.level = shade.battery};
  this->shade_.set_battery(shade.battery < 0 ? nullptr : &battery);
  for (size_t i = 0; i < shade.items.size(); i++)
    this->shade_.set_text(i, shade.items[i].text);
  if (shade.current != this->shade_current_)
    this->shade_.move_to(shade.current);
  this->shade_current_ = shade.current;
}

// ---------------- Full-screen UI ----------------

/// The parts of the one before are removed here, so nothing may point to them
void Screens::open_overlay_(bool to_edge) {
  this->view_ = {};
  this->overlay_.open(to_edge);
}

void Screens::show_overlay(const Control &control) {
  const bool select = control.type == ControlType::TEXT_SELECT;
  this->open_overlay_(select);
  View &view = this->view_;
  view.control = &control;
  if (select) {
    std::vector<MiddleOptions::Option> options;
    for (size_t i = 0; i < control.options.size(); i++)
      options.push_back({.text = control.options[i], .hue = control.hues.empty() ? OPTION_HUES[i % std::size(OPTION_HUES)] : control.hues[i]});
    std::vector<int> hues;
    for (const auto &option : options)
      hues.push_back(option.hue);
    view.option = std::lround(control.value);
    view.options = this->overlay_.add<MiddleOptions>(options);
    view.options->set(view.option);
    view.pages = this->overlay_.add<RingPage>(RingPage::Size::LARGE, RingPage::Side::RIGHT);
    view.pages->set(options.size(), view.option, hues);
  } else {
    view.level = this->overlay_.add<RingLevel>(control.hue);
    view.value = this->overlay_.add<MiddleValue>();
  }
  this->overlay_.add<RingBottomButton>()->set({.text = control.menu ? tr(Text::COMMON_BACK) : tr(Text::COMMON_OK)});
  this->refresh_overlay();
  this->overlay_.enter();
}

void Screens::refresh_overlay() {
  View &view = this->view_;
  if (view.control == nullptr)
    return;
  const Control &control = *view.control;
  ContainerOverlay::Tone tone{.hue = control.hue};
  if (view.level != nullptr) {
    const float level = (control.value - control.min) / (control.max - control.min);
    view.level->set(level);
    tone.brightness = level;
    view.value->set({.title = control.name, .value = std::to_string(std::lround(control.value)), .unit = control.unit});
  }
  if (view.options != nullptr) {
    for (size_t i = 0; i < control.options.size(); i++)
      view.options->set_text(i, control.options[i]);
    if (std::lround(control.value) != view.option) {
      view.option = std::lround(control.value);
      view.options->move_to(view.option);
      view.pages->move_to(view.option);
    }
  }
  this->overlay_.set_tone(tone);
}

void Screens::hide_overlay() {
  this->view_ = {};
  this->overlay_.close();
}

void Screens::flash_limit() {
  if (this->view_.level != nullptr) {
    this->view_.level->flash_limit();
  } else if (this->view_.pages != nullptr) {
    this->view_.pages->flash_limit();
  } else if (this->view_.ticks != nullptr) {
    this->view_.ticks->flash_limit();
  } else if (!this->overlay_.is_open() && this->shade_.is_open()) {
    this->shade_.flash_limit();
  }
}

void Screens::turned_field(bool up) {
  if (this->view_.fields != nullptr)
    this->view_.fields->turned(up);
}

void Screens::grab_overlay() {
  if (this->view_.options != nullptr)
    this->view_.options->grab();
}

void Screens::drag_overlay(float moved) {
  if (this->view_.options != nullptr)
    this->view_.options->drag(moved);
}

void Screens::release_overlay() {
  if (this->view_.options != nullptr)
    this->view_.options->release();
}

// ---------------- Countdown ----------------

void Screens::show_countdown(const Countdown &countdown, const TimeSteps &steps, const std::string &name, int own_hue,
                             TimeField held, uint32_t now, bool enter) {
  const bool set = countdown.state() == Countdown::State::SET, running = countdown.state() == Countdown::State::RUNNING;
  const int hue = set || running ? own_hue : style::HUE_LIGHT;
  this->open_overlay_(false);
  this->overlay_.set_tone({.hue = hue});
  // One tick for each time that can be chosen, while there is room for them
  if (held != TimeField::NONE || (set && steps.count() <= MAX_TIME_TICKS)) {
    this->view_.ticks = this->overlay_.add<RingTicks>(hue);
  } else {
    this->view_.level = this->overlay_.add<RingLevel>(hue);
  }
  this->view_.fields = this->overlay_.add<MiddleFields>(hue);
  this->view_.title = !set && !running ? tr(Text::TIMER_PAUSED)
                      : !name.empty()  ? name
                                       : tr(set ? Text::TIMER_TITLE : Text::TIMER_RUNNING);
  this->view_.action = this->canvas_.icon(this->overlay_.middle(), 56, this->canvas_.glyph(running ? "pause" : "play"),
                                          Palette(hue).line, C, 250);
  auto *button = this->overlay_.add<RingBottomButton>();
  if (running) {
    button->set({.icon = this->canvas_.glyph("home-variant"), .icon_size = 36});
  } else {
    button->set({.text = tr(set ? Text::COMMON_BACK : Text::COMMON_CANCEL)});
  }
  this->refresh_countdown(countdown, steps, held, 0, now);
  if (enter) {
    this->overlay_.enter();
  } else {
    this->overlay_.show();
  }
}

/// The numbers of a time, from its text. The last two are always minutes and seconds.
static std::vector<std::string> time_parts(const std::string &text) {
  std::vector<std::string> parts;
  size_t from = 0;
  for (size_t at; (at = text.find(':', from)) != std::string::npos; from = at + 1) {
    parts.push_back(text.substr(from, at - from));
    parts.push_back(":");
  }
  parts.push_back(text.substr(from));
  return parts;
}

/// "+1 min", or "+1:15" when it is not a whole number of minutes
static std::string format_added(int seconds) {
  const int size = std::abs(seconds);
  char number[16];
  if (size % 60 != 0 && size > 60) {
    snprintf(number, sizeof(number), "%d:%02d", size / 60, size % 60);
  } else {
    snprintf(number, sizeof(number), "%d", size < 60 ? size : size / 60);
  }
  const char *sign = seconds > 0 ? "+" : "-";
  if (size > 60 && size % 60 != 0)
    return std::string(sign) + number;
  return sign + tr(size < 60 ? Text::COMMON_SECONDS : Text::COMMON_MINUTES, number);
}

void Screens::refresh_countdown(const Countdown &countdown, const TimeSteps &steps, TimeField held, int added,
                                uint32_t now) {
  if (this->view_.fields == nullptr)
    return;
  const uint32_t left = countdown.left_ms(now);
  const bool set = countdown.state() == Countdown::State::SET;
  const int index = set ? steps.index(left / 1000) : 0, count = set ? steps.count() : 0;
  if (held != TimeField::NONE) {
    // The ring of a control for a time
    const int seconds = (left + 999) / 1000;
    if (held == TimeField::HOURS) {
      this->view_.ticks->set(24, std::min(seconds / 3600, 23), 6);
    } else {
      this->view_.ticks->set(60, (held == TimeField::MINUTES ? seconds / 60 : seconds) % 60, 5);
    }
  } else if (this->view_.ticks != nullptr) {
    this->view_.ticks->set(count, index, 5);
  }
  if (this->view_.level != nullptr) {
    // While the knob changes it, the gap shows how far that is from the time before
    const float before = countdown.before_level();
    this->view_.level->set(set ? static_cast<float>(index) / std::max(count - 1, 1) : countdown.level(now),
                           before < 1 ? before : NAN);
  }
  const std::string text = format_time(left);
  const std::vector<std::string> parts = time_parts(text);
  // While a finger is on a number, its arrows need the place of the title and the icon
  const bool holds = held != TimeField::NONE;
  int selected = MiddleFields::NOTHING;
  if (holds)
    selected = std::max(static_cast<int>(parts.size()) - 1 - 2 * (static_cast<int>(TimeField::SECONDS) - static_cast<int>(held)), 0);
  const int size = parts.size() < 5 ? 96 : text.size() < 8 ? 68 : 48;  // the pointer passes beside them
  const bool shows_added = added != 0 && !holds;
  this->view_.fields->set(holds         ? ""
                          : shows_added ? format_added(added)
                                        : this->view_.title,
                          {{.y = 170, .size = size, .parts = parts, .space = parts.size() < 5 ? 0.12f : 0.3f}}, selected,
                          shows_added);
  lv_obj_set_hidden(this->view_.action, holds);
}

TimeField Screens::time_field_at(int x, int y) const {
  if (this->view_.fields == nullptr || this->view_.action == nullptr)
    return TimeField::NONE;
  const int part = this->view_.fields->field_at(x, y);
  if (part == MiddleFields::NOTHING)
    return TimeField::NONE;
  return static_cast<TimeField>(static_cast<int>(TimeField::SECONDS) - (this->view_.fields->count() - 1 - part) / 2);
}

// ---- What is left, on Home

void Screens::show_timer_left(const std::string &text, int hue) {
  if (text == this->timer_left_ && hue == this->timer_hue_)
    return;
  if (hue != this->timer_hue_) {
    lv_obj_set_style_arc_color(this->timer_arc_, Palette(hue).active, LV_PART_MAIN);
    lv_obj_set_style_text_color(this->timer_text_, Palette(hue).ink, 0);
  }
  this->timer_left_ = text;
  this->timer_hue_ = hue;
  lv_obj_set_hidden(this->timer_layer_, text.empty());
  this->canvas_.set_text(this->timer_text_, this->canvas_.text_s, text, C, 20);
}

/// Larger than it looks, because it is at the edge
bool Screens::is_on_timer_left(int x, int y) const {
  float dx, dy;
  this->canvas_.to_design(x, y, dx, dy);
  return !this->timer_left_.empty() && dy < 64 && std::fabs(dx - C) < 100;
}

void Screens::show_time_is_up(const std::string &name) {
  this->open_overlay_(true);
  this->overlay_.set_tone({.hue = style::HUE_DANGER});
  this->overlay_.add<RingAlert>(style::HUE_DANGER);
  this->overlay_.add<MiddleStatus>()->set({.hue = style::HUE_DANGER,
                                           .icon = this->canvas_.glyph("bell-ring"),
                                           .text = name.empty() ? tr(Text::TIMER_FINISHED) : name});
  this->overlay_.enter();
}

void Screens::show_address(const std::string &name, const std::string &ip, int hue) {
  this->open_overlay_(true);
  this->overlay_.set_tone({.hue = hue});
  // The IP address is the larger one, because not every phone finds a name that ends in .local
  Canvas &canvas = this->canvas_;
  lv_obj_t *middle = this->overlay_.middle();
  canvas.icon(middle, 56, canvas.glyph("monitor-dashboard"), Palette(hue).line, C, 74);
  canvas.label(middle, canvas.text_s, tr(Text::SETTINGS_WEB_PAGE), style::muted(), C, 124);
  canvas.label(middle, canvas.text_m, ip.empty() ? tr(Text::SETTINGS_NO_NETWORK) : ip.c_str(), style::text(), C, 172,
               320);
  canvas.label(middle, canvas.text_s, ip.empty() ? "" : name.c_str(), style::text(), C, 222, 300);
  this->overlay_.add<RingBottomButton>()->set({.text = tr(Text::COMMON_OK)});
  this->overlay_.enter();
}

}  // namespace esphome::knob_remote
