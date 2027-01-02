#include "screens.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iterator>

#include "states.h"
#include "style.h"
#include "texts.h"

namespace esphome::knob_remote {

using namespace knob_ui;
using style::C;

static constexpr int MAX_TIME_TICKS = 60;
static constexpr int TIMER_LEFT_H = 36, TIMER_LEFT_DEG = 32;  ///< the time on Home

// ---------------- Text of a value ----------------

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

static std::string format_number(const Control &control) {
  const float value = control.shown();
  if (std::isnan(value))
    return tr(Text::STATE_UNKNOWN);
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

// ---------------- Select, Color and dates ----------------

/// The colours of the options go by order, because Home Assistant only has names
static constexpr int OPTION_HUES[] = {200, 165, 95, 15, 280, 45, 330, 240};

static std::string option_text(const Control &control, size_t index) {
  const std::string &option = control.options[index];
  if (control.source != nullptr && control.source->translated)
    return translate_option(option);
  return is_off_option(option) ? tr(Text::COMMON_OFF) : option;
}

static std::vector<MiddleOptions::Option> options_of(const Control &control) {
  std::vector<MiddleOptions::Option> options;
  size_t colored = 0;
  for (size_t i = 0; i < control.options.size(); i++) {
    const bool off = is_off_option(control.options[i]);
    options.push_back({.text = option_text(control, i),
                       .hue = !control.hues.empty() ? control.hues[i]
                              : off                 ? HUE_NONE
                                                    : OPTION_HUES[colored++ % std::size(OPTION_HUES)]});
  }
  return options;
}

/// Something is chosen, and not "off". A Select without "off" is never on.
static bool is_option_on(const Control &control) {
  const bool has_off = std::any_of(control.options.begin(), control.options.end(), is_off_option);
  return has_off && !std::isnan(control.shown()) && !is_off_option(control.options[std::lround(control.shown())]);
}

static std::string short_date(const Moment &moment) {
  char text[24];
  snprintf(text, sizeof(text), "%02d/%02d", moment.fields[Moment::MONTH], moment.fields[Moment::DAY]);
  return text;
}

static std::string state_text(const Control &control) {
  switch (control.type) {
    case ControlType::SWITCH:
      return tr(control.is_on ? Text::COMMON_ON : Text::COMMON_OFF);
    case ControlType::SLIDER:
      return format_short(control);
    case ControlType::SELECT:
    case ControlType::TEXT_SELECT:
      return std::isnan(control.shown()) ? tr(Text::STATE_UNKNOWN) : option_text(control, std::lround(control.shown()));
    case ControlType::DATE:
    case ControlType::DATETIME:
      return control.moment_known ? short_date(control.shown_moment()) : tr(Text::STATE_UNKNOWN);
    case ControlType::TIME:
      return control.moment_known ? control.shown_moment().time().substr(0, 5) : tr(Text::STATE_UNKNOWN);
    default:
      return control.is_read_only() ? read(control).short_text : control.title();
  }
}

/// The one line that a control shows on a panel: its name or its state
static std::string panel_text(const Control &control) {
  return control.show_state ? state_text(control) : control.title();
}

static const char *default_icon(const Control &control) {
  switch (control.type) {
    case ControlType::BUTTON:
      return "gesture-tap-button";
    case ControlType::SWITCH:
      return "power";
    case ControlType::SLIDER:
      return "brightness-6";
    case ControlType::PLUS_MINUS:
      return "plus";
    case ControlType::SELECT:
      return "format-list-bulleted";
    case ControlType::TEXT_SELECT:
      return "text-box-outline";
    case ControlType::COLOR:
      return "palette";
    case ControlType::DATE:
      return "calendar";
    case ControlType::TIME:
      return "clock-outline";
    case ControlType::DATETIME:
      return "calendar-clock";
    case ControlType::EVENT:
      return "gesture-tap-button";
    case ControlType::BINARY_SENSOR:
      return "check-circle";
    default:
      return "gauge";
  }
}

const char *Screens::control_glyph_(const Control &control) const {
  std::string name = control.icon;
  if (name.empty() && control.is_read_only())
    name = read(control).icon;
  if (name.empty())
    name = default_icon(control);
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
  this->screen_ = screen;
  this->root_ = this->canvas_.layer(screen);
  this->below_ = this->canvas_.layer(this->root_);
  this->base_ = this->canvas_.layer(this->below_);
  this->timer_layer_ = this->canvas_.layer(this->below_);
  this->timer_arc_ = this->canvas_.arc(this->timer_layer_, -TIMER_LEFT_DEG, TIMER_LEFT_DEG, style::CANVAS / 2, TIMER_LEFT_H, style::bg());
  this->timer_text_ = this->canvas_.label(this->timer_layer_, this->canvas_.text_s, "", style::text(), C, 20);
  lv_obj_set_hidden(this->timer_layer_, true);
  this->shade_.setup(this->below_);
  this->reading_.setup(this->root_);
  this->overlay_.setup(this->root_);
  this->overlay_.set_on_cover([this](bool covered) { lv_obj_set_hidden(this->below_, covered); });
}

void Screens::use_theme(bool light) {
  this->timer_hue_ = HUE_INHERIT;  // the colours are new
  style::light = light;
  lv_obj_set_style_bg_color(this->screen_, style::bg(), 0);  // in the gaps of a full-screen UI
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

void Screens::show_empty(const std::string &url, bool connected, int hue) {
  this->clear_base_();
  this->shown_ = Base::EMPTY;
  Canvas &canvas = this->canvas_;
  canvas.circle(this->base_, C, C, C, Palette(hue).inactive);
  MiddleStatus(canvas, this->base_)  // it has no animations, so LVGL keeps the rest
      .set({.hue = hue, .icon = canvas.glyph(connected ? "monitor-dashboard" : "wifi-sync"),
            .text = connected ? tr(Text::HOME_NOT_SET_UP) : tr(Text::HOME_CONNECTING)});
  // The web page also works without Home Assistant, so its address is always there
  canvas.label(this->base_, canvas.text_s, connected ? tr(Text::HOME_ADD_PAGE) : tr(Text::HOME_WAIT_FOR_HA), style::text(), C,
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
    const auto items = this->info_items_(*this->info_config_, *this->info_page_);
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

/// From this size on, a number has its own font, and its unit is smaller
static constexpr int LARGE_NUMBER = 52;

/// Where the user has put them
std::vector<ContainerInfoCard::Item> Screens::free_items_(const Config &config, const Page &page) const {
  using Kind = ContainerInfoCard::Item::Kind;
  std::vector<ContainerInfoCard::Item> items;
  for (const InfoItem &source : page.info_items) {
    ContainerInfoCard::Item item{.x = source.x,
                                 .y = source.y,
                                 .size = source.size,
                                 .width = source.width,
                                 .height = source.height,
                                 .color = Palette(config.resolve_hue(page, source.hue)).line,
                                 .text = source.text};
    if (source.kind == InfoItem::Kind::ICON) {
      item.kind = Kind::ICON;
      item.width = item.height = 0;
      item.text = this->canvas_.glyph(source.text);
    } else if (source.kind == InfoItem::Kind::VALUE) {
      const Reading reading = read(*source.reading);
      if (reading.number.empty()) {
        item.text = reading.text;
      } else if (source.size < LARGE_NUMBER) {
        item.text = reading.number + reading.unit;
      } else {
        item.kind = Kind::NUMBER;
        item.text = reading.number;
        item.unit = reading.unit;
      }
    }
    items.push_back(std::move(item));
  }
  return items;
}

/// Icon, page name, value and name of the control, centred as one group
std::vector<ContainerInfoCard::Item> Screens::info_items_(const Config &config, const Page &page) const {
  using Kind = ContainerInfoCard::Item::Kind;
  if (page.info_free)
    return this->free_items_(config, page);
  const int hue = config.resolve_hue(page, page.info_control->hue);
  const Control &control = *page.info_control;
  const bool slider = control.type == ControlType::SLIDER, is_switch = control.type == ControlType::SWITCH;
  // Which control the knob changes when the screen is held
  const bool has_state = control.type != ControlType::BUTTON && control.type != ControlType::PLUS_MINUS &&
                         control.type != ControlType::COLOR;
  const bool has_name = has_state && control.title() != page.name;

  // Visible height of each line, and the space above it
  const float value_height = (slider ? 96 : 40) * 0.72f, value_gap = slider ? 20 : 18;
  float y = C - (56 + 14 + 22 + value_gap + value_height + (has_name ? 24 + 20 : 0)) / 2;
  std::vector<ContainerInfoCard::Item> items;
  items.push_back({.kind = Kind::ICON,
                   .y = y + 28,
                   .size = 56,
                   .color = is_switch && !control.is_on ? style::text() : Palette(hue).line,
                   .text = this->control_glyph_(control)});
  y += 56 + 14;
  items.push_back({.y = y + 11, .width = 250, .color = style::muted(), .text = page.name});
  y += 22 + value_gap;
  if (slider) {
    items.push_back({.kind = Kind::NUMBER, .y = y + value_height / 2, .size = 96, .width = 250,
                     .text = format_number(control), .unit = unit_of(control)});
  } else {
    items.push_back({.y = y + value_height / 2, .size = 40, .width = 290,
                     .text = !has_state ? control.title()
                             : control.type == ControlType::DATETIME && control.moment_known
                                 ? state_text(control) + " " + control.shown_moment().time().substr(0, 5)
                                 : state_text(control)});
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
        .set({.hue = style::HUE_DANGER, .icon = canvas.glyph("wifi-off"), .text = tr(Text::STATE_DISCONNECTED)});
  } else if (page.info_control == nullptr && !page.info_free) {
    canvas.label(card, canvas.text_m, page.name.c_str(), style::text(), C, C, 290);
  } else {
    auto info = std::make_unique<ContainerInfoCard>(canvas, card, this->info_items_(config, page));
    if (!current)
      return;
    this->info_ = std::move(info);
    this->info_page_ = &page;
    this->info_config_ = &config;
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
    // The Home theme colours what belongs to Home and not to one of the pages
    const size_t count = config.home_hue == HUE_NONE ? 0 : config.pages.size();
    this->pages_->set(config.pages.size(), page_index, std::vector<int>(count, config.home_hue));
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
                 .read_only = control.is_read_only(),
                 .icon = this->control_glyph_(control),
                 .text = panel_text(control),
                 .on = (control.type == ControlType::SWITCH && control.is_on) || (control.is_select() && is_option_on(control)),
                 .plus_minus = control.type == ControlType::PLUS_MINUS};
  if (slider && !std::isnan(control.shown()))
    item.level = level_of(control, control.shown());
  if (slider && center && control.show_state) {
    item.number = format_number(control);
    item.unit = unit_of(control);
  }
  if (!control.show_state)
    return item;
  if (control.type == ControlType::COLOR && !std::isnan(control.shown()))
    item.color = color_of_hue(control.shown());
  if (control.type == ControlType::DATETIME && control.moment_known)
    item.second = control.shown_moment().time().substr(0, 5);
  if (control.is_read_only() && center) {
    const Reading reading = read(control);
    item.number = reading.number;
    item.unit = reading.unit;
    item.text = reading.text;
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
    PanelItem item = this->panel_item_(*control, config.resolve_hue(page, control->hue));
    item.disabled = offline;
    item.focused = control.get() == focus && !offline;
    controls.push_back(control.get());
    items.push_back(std::move(item));
  }
  auto layout = std::make_unique<PanelLayout>(this->canvas_, card, items);
  if (offline) {
    MiddleStatus(this->canvas_, card)
        .set({.hue = style::HUE_DANGER, .icon = this->canvas_.glyph("wifi-off"), .text = tr(Text::STATE_DISCONNECTED)});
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
  if (control.is_read_only()) {
    this->hide_overlay();
    this->view_.control = &control;
    this->reading_.open(control, hue, this->control_glyph_(control));
    return;
  }
  this->reading_.close();
  this->open_overlay_(control.type == ControlType::SWITCH || control.type == ControlType::BUTTON || control.is_select());
  View &view = this->view_;
  view.control = &control;
  view.hue = hue;
  view.held = held;
  const char *button = control.needs_apply() ? tr(Text::COMMON_BACK) : tr(Text::COMMON_OK);
  switch (control.type) {
    case ControlType::SELECT:
    case ControlType::TEXT_SELECT: {
      const std::vector<MiddleOptions::Option> options = options_of(control);
      std::vector<int> hues;
      for (const auto &option : options)
        hues.push_back(option.hue);
      view.option = std::isnan(control.shown()) ? 0 : std::lround(control.shown());
      if (options.empty()) {
        view.value = this->overlay_.add<MiddleValue>();
      } else {
        view.options = this->overlay_.add<MiddleOptions>(options);
        view.options->set(view.option);
        view.pages = this->overlay_.add<RingPage>(RingPage::Size::LARGE, RingPage::Side::RIGHT);
        view.pages->set(options.size(), view.option, hues);
      }
      this->overlay_.add<RingBottomButton>()->set({.text = button});
      break;
    }
    case ControlType::COLOR:
      view.spectrum = this->overlay_.add<RingSpectrum>(RingSpectrum::Colors::HUES);
      view.color = this->overlay_.add<MiddleColor>();
      this->overlay_.add<RingBottomButton>()->set({.text = button});
      break;
    case ControlType::DATE:
    case ControlType::TIME:
    case ControlType::DATETIME:
      view.ticks = this->overlay_.add<RingTicks>(hue);
      view.fields = this->overlay_.add<MiddleFields>(hue);
      this->overlay_.add<RingBottomButton>()->set({.text = button});
      break;
    case ControlType::SLIDER:
      if (is_property(control, "color_temp")) {
        view.spectrum = this->overlay_.add<RingSpectrum>();
      } else {
        view.level = this->overlay_.add<RingLevel>(hue);
      }
      view.value = this->overlay_.add<MiddleValue>();
      this->overlay_.add<RingBottomButton>()->set({.text = button});
      break;
    case ControlType::PLUS_MINUS:
      view.spin = this->overlay_.add<RingSpinDirection>(hue);
      view.icon = this->overlay_.add<MiddleIcon>(hue, MiddleIcon::Kind::PLUS_MINUS);
      this->overlay_.add<RingBottomButton>()->set({.text = tr(Text::COMMON_OK)});
      break;
    case ControlType::SWITCH:
      view.trigger = this->overlay_.add<RingTrigger>(hue);
      view.icon = this->overlay_.add<MiddleIcon>(hue, MiddleIcon::Kind::SWITCH);
      break;
    case ControlType::BUTTON:
      view.trigger = this->overlay_.add<RingTrigger>(hue);
      view.icon = this->overlay_.add<MiddleIcon>(hue, MiddleIcon::Kind::BUTTON);
      break;
    default:
      break;
  }
  if (control.needs_apply() && !control.menu)
    view.check = this->overlay_.add<MiddleCheck>(control.type == ControlType::COLOR);
  this->refresh_overlay();
  this->overlay_.enter();
}

void Screens::refresh_overlay() {
  View &view = this->view_;
  if (view.control == nullptr)
    return;
  const Control &control = *view.control;
  if (control.is_read_only()) {
    this->reading_.refresh(this->control_glyph_(control));
    return;
  }
  const bool is_switch = control.type == ControlType::SWITCH, on = is_switch && control.is_on;
  ContainerOverlay::Tone tone{.hue = view.hue, .filled = on};
  const bool changed = control.is_date() ? control.moment_changed
                                         : !std::isnan(control.draft) && control.draft != control.value;
  if (view.check != nullptr)
    view.check->set(changed);

  if (view.level != nullptr || view.spectrum != nullptr) {
    const float level = level_of(control, control.shown());
    const float before =
        view.check != nullptr && changed && !std::isnan(control.value) ? level_of(control, control.value) : NAN;
    if (view.level != nullptr)
      view.level->set(level, before);
    if (view.spectrum != nullptr)
      view.spectrum->set(level, before);
    if (is_property(control, "color_temp"))
      tone.temperature = level;
    if (is_property(control, "brightness"))
      tone.brightness = level;
  }
  if (view.value != nullptr && control.type == ControlType::SLIDER)
    view.value->set({.title = control.title(), .value = format_number(control), .unit = unit_of(control)});
  if (view.value != nullptr && control.is_select())
    view.value->set({.title = control.title(), .value = tr(Text::STATE_UNKNOWN)});
  if (view.color != nullptr)
    view.color->set(control.title(), std::isnan(control.shown()) ? style::surface() : color_of_hue(control.shown()));
  if (view.fields != nullptr)
    this->refresh_date_(control);
  if (view.options != nullptr && control.menu) {
    for (size_t i = 0; i < control.options.size(); i++)
      view.options->set_text(i, control.options[i]);
  }
  if (view.options != nullptr && !std::isnan(control.shown()) && std::lround(control.shown()) != view.option) {
    view.option = std::lround(control.shown());
    view.options->move_to(view.option);
    view.pages->move_to(view.option);
  }
  if (view.trigger != nullptr)
    view.trigger->set_waiting(!on);
  if (view.icon != nullptr) {
    view.icon->set({.icon = this->control_glyph_(control),
                    .text = is_switch ? tr(on ? Text::COMMON_ON : Text::COMMON_OFF) : control.title().c_str(),
                    .title = control.title(),
                    .hint = view.held && view.trigger != nullptr ? tr(Text::CONTROL_TURN_TO_RUN) : "",
                    .off = is_switch && !on,
                    .filled = on});
  }
  this->overlay_.set_tone(tone);
}

// ---- Dates

/// Where a number is among the parts of all rows. Between two numbers of a row there is a sign.
static int part_of_field(const Control &control, int field) {
  const bool after_date = control.type == ControlType::DATETIME && field >= Moment::HOUR;
  return (field - control.first_field()) * 2 - after_date;
}

void Screens::refresh_date_(const Control &control) {
  const Moment &moment = control.shown_moment();
  std::string text[Moment::FIELDS];
  for (int i = 0; i < Moment::FIELDS; i++) {
    char number[16];
    snprintf(number, sizeof(number), i == Moment::YEAR ? "%04d" : "%02d", moment.fields[i]);
    text[i] = control.moment_known ? number : "--";
  }
  const std::vector<std::string> date{text[0], "/", text[1], "/", text[2]}, time{text[3], ":", text[4]};
  std::vector<MiddleFields::Row> rows;
  if (control.type == ControlType::DATE) {
    rows = {{172, 44, date}};
  } else if (control.type == ControlType::TIME) {
    rows = {{172, 68, time}};
  } else {
    rows = {{128, 32, date}, {196, 48, time}};
  }
  this->view_.fields->set(control.title(), rows, part_of_field(control, control.field));
  const Moment::Range range = moment.range(control.field);
  this->view_.ticks->set(range.last - range.first + 1, moment.fields[control.field] - range.first, range.major);
}

int Screens::field_at(int x, int y) const {
  if (this->view_.fields == nullptr || this->view_.control == nullptr)
    return -1;
  const Control &control = *this->view_.control;
  const int part = this->view_.fields->field_at(x, y);
  for (int field = control.first_field(); field <= control.last_field(); field++) {
    if (part_of_field(control, field) == part)
      return field;
  }
  return -1;
}

void Screens::turned_field(bool up) {
  if (this->view_.fields != nullptr)
    this->view_.fields->turned(up);
}

// ---- The finger

void Screens::grab_overlay() {
  if (this->view_.options != nullptr)
    this->view_.options->grab();
  this->reading_.grab();
}

void Screens::drag_overlay(float moved) {
  if (this->view_.options != nullptr)
    this->view_.options->drag(moved);
  this->reading_.drag(moved);
}

void Screens::release_overlay() {
  if (this->view_.options != nullptr)
    this->view_.options->release();
  this->reading_.release();
}

void Screens::hide_overlay() {
  this->reading_.close();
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
  } else if (this->view_.pages != nullptr) {
    this->view_.pages->flash_limit();
  } else if (this->view_.ticks != nullptr) {
    this->view_.ticks->flash_limit();
  } else if (this->reading_.is_open()) {
    this->reading_.flash_limit();
  } else if (this->overlay_.is_open()) {
    return;
  } else if (this->shade_.is_open()) {
    this->shade_.flash_limit();
  } else if (this->pages_ != nullptr) {
    this->pages_->flash_limit();
  }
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

void Screens::show_battery_warning(bool is_empty) {
  this->open_overlay_(true);
  this->overlay_.set_tone({.hue = style::HUE_DANGER});
  this->overlay_.add<MiddleStatus>()->set({.hue = style::HUE_DANGER,
                                           .icon = this->canvas_.glyph(is_empty ? "power-plug-off" : "power-plug"),
                                           .text = tr(is_empty ? Text::BATTERY_EMPTY : Text::BATTERY_LOW)});
  this->canvas_.label(this->overlay_.middle(), this->canvas_.text_s,
                      tr(is_empty ? Text::BATTERY_TURNING_OFF : Text::BATTERY_CHARGE), style::text(), C, 316, 230);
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
