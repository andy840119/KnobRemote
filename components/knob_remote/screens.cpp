#include "screens.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "style.h"

namespace esphome::knob_remote {

using namespace knob_ui;
using style::C;

// ---------------- Text of a value ----------------

std::string format_time(uint32_t ms) {
  const unsigned seconds = (ms + 999) / 1000;
  char text[16];
  snprintf(text, sizeof(text), "%02u:%02u", seconds / 60, seconds % 60);
  return text;
}

static std::string format_number(const Control &control) {
  const float value = control.shown();
  if (std::isnan(value))
    return style::TEXT_UNKNOWN;
  // As many decimals as the step needs, up to two
  int decimals = 0;
  for (float step = control.whole ? 1 : control.step; decimals < 2 && std::fabs(step - std::round(step)) > 0.001f; step *= 10)
    decimals++;
  char buf[24];
  snprintf(buf, sizeof(buf), "%.*f", decimals, value);
  return buf;
}

/// Not for a value that is not known
static std::string unit_of(const Control &control) { return std::isnan(control.shown()) ? "" : control.unit; }

/// Short, for the ring: "80%", "26°", "4000"
static std::string format_short(const Control &control) {
  const std::string unit = unit_of(control);
  return format_number(control) + (unit == "%" ? "%" : unit.starts_with("°") ? "°" : "");
}

static float level_of(const Control &control, float value) {
  return std::isnan(value) ? 0 : std::clamp((value - control.min) / (control.max - control.min), 0.0f, 1.0f);
}

static bool is_property(const Control &control, const char *key) {
  return control.property != nullptr && std::strcmp(control.property->key, key) == 0;
}

/// The one line that a control shows on a panel: its name or its state
static std::string panel_text(const Control &control) {
  if (!control.show_state)
    return control.title();
  if (control.type == ControlType::SWITCH)
    return control.is_on ? style::TEXT_ON : style::TEXT_OFF;
  return control.type == ControlType::SLIDER ? format_short(control) : control.title();
}

const char *Screens::control_glyph_(const Control &control) const {
  std::string name = control.icon;
  if (name.empty()) {
    name = control.type == ControlType::BUTTON   ? "gesture-tap-button"
           : control.type == ControlType::SWITCH ? "power"
           : control.type == ControlType::SLIDER ? "brightness-6"
                                                 : "plus";
  }
  if (control.type == ControlType::SWITCH) {
    // Some icons have a version for on and for off
    const char *state = this->canvas_.glyph(name + (control.is_on ? "-on" : "-off"));
    if (state[0] != '\0')
      return state;
  }
  return this->canvas_.glyph(name);
}

// ---------------- Setup ----------------

void Screens::setup(lv_obj_t *screen) {
  this->root_ = this->canvas_.layer(screen);
  this->below_ = this->canvas_.layer(this->root_);
  this->base_ = this->canvas_.layer(this->below_);
  this->shade_.setup(this->below_);
  this->overlay_.setup(this->root_);
  this->overlay_.set_on_cover([this](bool covered) { lv_obj_set_hidden(this->below_, covered); });
}

void Screens::clear_base_() {
  this->shown_ = Base::NONE;
  this->pages_ = nullptr;
  this->button_ = nullptr;
  this->layout_ = nullptr;
  this->info_ = nullptr;
  this->slide_ = nullptr;
  this->controls_.clear();
  this->items_.clear();
  lv_obj_clean(this->base_);
}

void Screens::show_empty(const std::string &url, bool connected) {
  this->clear_base_();
  this->shown_ = Base::EMPTY;
  Canvas &canvas = this->canvas_;
  canvas.circle(this->base_, C, C, C, Palette(style::HUE_SYSTEM).inactive);
  MiddleStatus(canvas, this->base_)  // it has no animations, so LVGL keeps the rest
      .set({.icon = canvas.glyph(connected ? "monitor-dashboard" : "wifi-sync"),
            .text = connected ? style::TEXT_EMPTY : style::TEXT_CONNECTING});
  // The web page also works without Home Assistant, so its address is always there
  canvas.label(this->base_, canvas.text_s, connected ? style::TEXT_ADD_PAGE : style::TEXT_WAIT_FOR_HA, style::text(), C,
               42, 228);
  canvas.label(this->base_, canvas.text_s, url.c_str(), style::text(), C, 318, 228);
}

// ---------------- Cards that slide sideways: info cards and panels ----------------

void Screens::show_card_(Base base, const CarouselSlide::Card &card, int direction) {
  if (this->shown_ != base) {
    this->clear_base_();
    this->shown_ = base;
    this->slide_ = std::make_unique<CarouselSlide>(
        this->canvas_, this->base_, base == Base::HOME ? CarouselSlide::Kind::INFO : CarouselSlide::Kind::PANEL);
  }
  this->slide_->show(card.build, card.color, direction);
}

void Screens::grab() {
  if (this->slide_ != nullptr)
    this->slide_->grab();
}

void Screens::release() {
  if (this->slide_ != nullptr)
    this->slide_->release();
}

void Screens::refresh() {
  if (this->info_ != nullptr) {
    const auto items = this->info_items_(*this->info_page_, this->info_hue_);
    for (size_t i = 0; i < items.size(); i++)
      this->info_->set(i, items[i]);
  }
  for (size_t i = 0; this->layout_ != nullptr && i < this->controls_.size(); i++)
    this->layout_->set(i, this->panel_item_(*this->controls_[i], this->items_[i].hue));
}

// ---------------- Home ----------------

/// The dark shade of the page tells which page this is, also when the device is off
static lv_color_t page_color(const Config &config, size_t page_index) {
  const int hue = config.pages[page_index].hue;
  return Palette(hue != HUE_INHERIT ? hue : config.hue).inactive;
}

/// Icon, page name, value and name of the control, centred as one group
std::vector<ContainerInfoCard::Item> Screens::info_items_(const Page &page, int hue) const {
  using Kind = ContainerInfoCard::Item::Kind;
  const Control &control = *page.info_control;
  const bool slider = control.type == ControlType::SLIDER, is_switch = control.type == ControlType::SWITCH;
  // Which control the knob changes when the screen is held
  const bool has_name = (slider || is_switch) && control.title() != page.name;

  // Visible height of each line, and the space above it
  const float value_height = (slider ? 96 : 40) * 0.72f, value_gap = slider ? 20 : 18;
  float y = C - (56 + 14 + 22 + value_gap + value_height + (has_name ? 24 + 20 : 0)) / 2;
  std::vector<ContainerInfoCard::Item> items;
  items.push_back({.kind = Kind::ICON,
                   .y = y + 28,
                   .size = 56,
                   .color = is_switch && !control.is_on ? style::text() : Palette(hue).active,
                   .text = this->control_glyph_(control)});
  y += 56 + 14;
  items.push_back({.y = y + 11, .width = 250, .color = style::muted(), .text = page.name});
  y += 22 + value_gap;
  if (slider) {
    items.push_back({.kind = Kind::NUMBER, .y = y + value_height / 2, .size = 96, .width = 250,
                     .text = format_number(control), .unit = unit_of(control)});
  } else {
    items.push_back({.y = y + value_height / 2, .size = 40, .width = 290,
                     .text = is_switch ? (control.is_on ? style::TEXT_ON : style::TEXT_OFF) : control.title()});
  }
  y += value_height + 24;
  if (has_name)
    items.push_back({.y = y + 10, .width = 220, .color = style::muted(), .text = control.title()});
  return items;
}

void Screens::home_card_(lv_obj_t *card, const Config &config, size_t page_index, bool offline, bool current) {
  const Page &page = config.pages[page_index];
  Canvas &canvas = this->canvas_;
  if (current)
    this->info_ = nullptr;
  if (offline) {
    canvas.label(card, canvas.text_s, page.name.c_str(), style::muted(), C, 44, 190);
    MiddleStatus(canvas, card)
        .set({.hue = style::HUE_DANGER, .icon = canvas.glyph("wifi-off"), .text = style::TEXT_OFFLINE});
  } else if (page.info_control == nullptr) {
    canvas.label(card, canvas.text_m, page.name.c_str(), style::text(), C, C, 290);
  } else {
    const int hue = config.resolve_hue(page, *page.info_control);
    auto info = std::make_unique<ContainerInfoCard>(canvas, card, this->info_items_(page, hue));
    if (!current)
      return;
    this->info_ = std::move(info);
    this->info_page_ = &page;
    this->info_hue_ = hue;
  }
}

void Screens::show_home(const Config &config, size_t page_index, bool offline, int direction) {
  const bool first = this->shown_ != Base::HOME;
  this->show_card_(Base::HOME,
                   {[&](lv_obj_t *card) { this->home_card_(card, config, page_index, offline, true); },
                    page_color(config, page_index)},
                   direction);
  if (first)
    this->pages_ = std::make_unique<RingPage>(this->canvas_, this->base_, RingPage::Size::SMALL, RingPage::Side::BOTTOM);
  if (first || direction == 0) {
    this->pages_->set(config.pages.size(), page_index);
  } else {
    this->pages_->move_to(page_index);
  }
}

void Screens::drag_home(const Config &config, size_t page_index, bool offline, float moved) {
  if (this->shown_ != Base::HOME)
    return;
  this->slide_->drag(moved, [&](int step) -> std::optional<CarouselSlide::Card> {
    const int index = static_cast<int>(page_index) + step;
    if (index < 0 || index >= static_cast<int>(config.pages.size()))
      return {};
    return CarouselSlide::Card{[this, &config, index, offline](lv_obj_t *card) {
                                 this->home_card_(card, config, index, offline, false);
                               },
                               page_color(config, index)};
  });
}

// ---------------- Panel ----------------

PanelItem Screens::panel_item_(const Control &control, int hue) const {
  const bool slider = control.type == ControlType::SLIDER, center = control.layout == LayoutType::CENTER;
  PanelItem item{.center = center,
                 .angle = control.angle,
                 .width = control.width,
                 .hue = hue,
                 .icon = this->control_glyph_(control),
                 .text = panel_text(control),
                 .on = control.type == ControlType::SWITCH && control.is_on,
                 .plus_minus = control.type == ControlType::PLUS_MINUS};
  if (slider && !std::isnan(control.shown()))
    item.level = level_of(control, control.shown());
  if (slider && center && control.show_state) {
    item.number = format_number(control);
    item.unit = unit_of(control);
  }
  return item;
}

void Screens::panel_card_(lv_obj_t *card, const Config &config, const Page &page, size_t panel_index,
                          const Control *focus, bool offline, bool current) {
  std::vector<const Control *> controls;
  std::vector<PanelItem> items;
  for (const auto &control : page.panels[panel_index].controls) {
    if (offline && control->layout == LayoutType::CENTER)
      continue;  // "disconnected" takes its place
    PanelItem item = this->panel_item_(*control, config.resolve_hue(page, *control));
    item.disabled = offline;
    item.focused = control.get() == focus && !offline;
    controls.push_back(control.get());
    items.push_back(std::move(item));
  }
  auto layout = std::make_unique<PanelLayout>(this->canvas_, card, items);
  if (offline) {
    MiddleStatus(this->canvas_, card)
        .set({.hue = style::HUE_DANGER, .icon = this->canvas_.glyph("wifi-off"), .text = style::TEXT_OFFLINE});
  }
  if (!current)
    return;  // LVGL keeps the objects
  this->controls_ = std::move(controls);
  this->items_ = std::move(items);
  this->layout_ = offline ? nullptr : std::move(layout);
}

void Screens::show_panel(const Config &config, const Page &page, size_t panel_index, const Control *focus, bool offline,
                         int direction) {
  const bool first = this->shown_ != Base::PANEL;
  this->show_card_(Base::PANEL,
                   {[&](lv_obj_t *card) { this->panel_card_(card, config, page, panel_index, focus, offline, true); },
                    style::bg()},
                   direction);
  const int count = page.panels.size();
  if (first) {
    this->button_ = std::make_unique<RingBottomButton>(this->canvas_, this->base_, this->canvas_.panel_look());
    this->pages_ = std::make_unique<RingPage>(this->canvas_, this->base_, RingPage::Size::SMALL, RingPage::Side::BOTTOM);
    this->button_->set({.icon = this->canvas_.glyph("home-variant"),
                        .icon_size = count > 1 ? 32 : 36,
                        .icon_y = count > 1 ? 135 : 146,
                        .dark = true});
  }
  if (first || direction == 0) {
    this->pages_->set(count, panel_index);
  } else {
    this->pages_->move_to(panel_index);
  }
}

void Screens::drag_panel(const Config &config, const Page &page, size_t panel_index, bool offline, float moved) {
  if (this->shown_ != Base::PANEL)
    return;
  this->slide_->drag(moved, [&](int step) -> std::optional<CarouselSlide::Card> {
    const int index = static_cast<int>(panel_index) + step;
    if (index < 0 || index >= static_cast<int>(page.panels.size()))
      return {};
    return CarouselSlide::Card{[this, &config, &page, index, offline](lv_obj_t *card) {
                                 this->panel_card_(card, config, page, index, nullptr, offline, false);
                               },
                               style::bg()};
  });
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

void Screens::show_overlay(const Control &control, int hue, bool held) {
  this->open_overlay_(control.type == ControlType::SWITCH || control.type == ControlType::BUTTON);
  View &view = this->view_;
  view.control = &control;
  view.hue = hue;
  view.held = held;
  switch (control.type) {
    case ControlType::SLIDER:
      if (is_property(control, "color_temp")) {
        view.spectrum = this->overlay_.add<RingSpectrum>();
      } else {
        view.level = this->overlay_.add<RingLevel>(hue);
      }
      view.value = this->overlay_.add<MiddleValue>();
      this->overlay_.add<RingBottomButton>()->set({.text = control.immediate ? style::TEXT_OK : style::TEXT_BACK});
      if (!control.immediate)
        view.check = this->overlay_.add<MiddleCheck>();
      break;
    case ControlType::PLUS_MINUS:
      view.spin = this->overlay_.add<RingSpinDirection>(hue);
      view.icon = this->overlay_.add<MiddleIcon>(hue, MiddleIcon::Kind::PLUS_MINUS);
      this->overlay_.add<RingBottomButton>()->set({.text = style::TEXT_OK});
      break;
    case ControlType::SWITCH:
      view.trigger = this->overlay_.add<RingTrigger>(hue);
      view.icon = this->overlay_.add<MiddleIcon>(hue, MiddleIcon::Kind::SWITCH);
      break;
    case ControlType::BUTTON:
      view.trigger = this->overlay_.add<RingTrigger>(hue);
      view.icon = this->overlay_.add<MiddleIcon>(hue, MiddleIcon::Kind::BUTTON);
      break;
  }
  this->refresh_overlay();
  this->overlay_.enter();
}

void Screens::refresh_overlay() {
  const View &view = this->view_;
  if (view.control == nullptr)
    return;
  const Control &control = *view.control;
  const bool is_switch = control.type == ControlType::SWITCH, on = is_switch && control.is_on;
  ContainerOverlay::Tone tone{.hue = view.hue, .filled = on};

  if (control.type == ControlType::SLIDER) {
    const float level = level_of(control, control.shown());
    const bool waiting = !control.immediate && !std::isnan(control.draft) && control.draft != control.value;
    const float before = waiting && !std::isnan(control.value) ? level_of(control, control.value) : NAN;
    if (view.level != nullptr)
      view.level->set(level, before);
    if (view.spectrum != nullptr)
      view.spectrum->set(level, before);
    if (view.check != nullptr)
      view.check->set(waiting);
    view.value->set({.title = control.title(), .value = format_number(control), .unit = unit_of(control)});
    if (view.spectrum != nullptr) {
      tone.temperature = level;
    } else if (is_property(control, "brightness")) {
      tone.brightness = level;
    }
  }
  if (view.trigger != nullptr)
    view.trigger->set_waiting(!on);
  if (view.icon != nullptr) {
    view.icon->set({.icon = this->control_glyph_(control),
                    .text = is_switch ? (on ? style::TEXT_ON : style::TEXT_OFF) : control.title(),
                    .title = control.title(),
                    .hint = view.held && view.trigger != nullptr ? style::TEXT_TURN_TO_RUN : "",
                    .off = is_switch && !on,
                    .filled = on});
  }
  this->overlay_.set_tone(tone);
}

void Screens::hide_overlay() {
  this->view_ = {};
  this->overlay_.close();
}

void Screens::play_trigger() {
  if (this->view_.trigger == nullptr)
    return;
  this->view_.held = false;  // the hint is not true any more
  this->refresh_overlay();
  this->view_.trigger->play();
}

void Screens::flash_side(bool plus) {
  if (this->view_.spin == nullptr)
    return;
  this->view_.spin->flash(plus);
  this->view_.icon->flash(plus);
}

void Screens::flash_limit() {
  if (this->view_.level != nullptr) {
    this->view_.level->flash_limit();
  } else if (this->view_.spectrum != nullptr) {
    this->view_.spectrum->flash_limit();
  } else if (this->overlay_.is_open()) {
    return;
  } else if (this->shade_.is_open()) {
    this->shade_.flash_limit();
  } else if (this->pages_ != nullptr) {
    this->pages_->flash_limit();
  }
}

// ---------------- Countdown ----------------

void Screens::show_countdown(const Countdown &countdown, uint32_t now, bool enter) {
  const bool set = countdown.state() == Countdown::State::SET, running = countdown.state() == Countdown::State::RUNNING;
  const int hue = set || running ? style::HUE_SYSTEM : style::HUE_LIGHT;
  this->open_overlay_(false);
  this->overlay_.set_tone({.hue = hue});
  // While it runs there is no pointer, because the knob does not change it
  if (set) {
    this->view_.level = this->overlay_.add<RingLevel>(hue);
  } else {
    this->view_.progress = this->overlay_.add<RingProgress>(hue);
  }
  this->view_.value = this->overlay_.add<MiddleValue>();
  this->view_.title = set ? style::TEXT_COUNTDOWN : running ? style::TEXT_COUNTDOWN_RUNNING : style::TEXT_COUNTDOWN_PAUSED;
  this->overlay_.add<RingBottomButton>()->set({.icon = this->canvas_.glyph(running ? "pause" : "play"),
                                               .filled_hue = running ? RingBottomButton::NOT_FILLED : hue});
  this->refresh_countdown(countdown, now);
  if (enter) {
    this->overlay_.enter();
  } else {
    this->overlay_.show();
  }
}

void Screens::refresh_countdown(const Countdown &countdown, uint32_t now) {
  if (this->view_.level != nullptr)
    this->view_.level->set(countdown.level(now));
  if (this->view_.progress != nullptr)
    this->view_.progress->set(countdown.level(now));
  if (this->view_.value != nullptr)
    this->view_.value->set({.title = this->view_.title, .value = format_time(countdown.left_ms(now))});
}

void Screens::show_time_is_up() {
  this->open_overlay_(true);
  this->overlay_.set_tone({.hue = style::HUE_DANGER});
  this->overlay_.add<RingAlert>(style::HUE_DANGER);
  this->overlay_.add<MiddleStatus>()->set(
      {.hue = style::HUE_DANGER, .icon = this->canvas_.glyph("bell-ring"), .text = style::TEXT_TIME_IS_UP});
  this->overlay_.enter();
}

}  // namespace esphome::knob_remote
