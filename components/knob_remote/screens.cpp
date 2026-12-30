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

/// The colours of the options go by order
static constexpr int OPTION_HUES[] = {200, 165, 95, 15, 280, 45, 330, 240};

// ---------------- Setup ----------------

void Screens::setup(lv_obj_t *screen) {
  this->screen_ = screen;
  this->root_ = this->canvas_.layer(screen);
  this->below_ = this->canvas_.layer(this->root_);
  this->shade_.setup(this->below_);
  this->overlay_.setup(this->root_);
  this->overlay_.set_on_cover([this](bool covered) { lv_obj_set_hidden(this->below_, covered); });
}

void Screens::use_theme(bool light) {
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
  this->overlay_.add<RingBottomButton>()->set({.text = control.menu ? tr(texts::BACK) : style::TEXT_OK});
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
  } else if (!this->overlay_.is_open() && this->shade_.is_open()) {
    this->shade_.flash_limit();
  }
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

void Screens::show_address(const std::string &name, const std::string &ip, int hue) {
  this->open_overlay_(true);
  this->overlay_.set_tone({.hue = hue});
  // The IP address is the larger one, because not every phone finds a name that ends in .local
  Canvas &canvas = this->canvas_;
  lv_obj_t *middle = this->overlay_.middle();
  canvas.icon(middle, 56, canvas.glyph("monitor-dashboard"), Palette(hue).line, C, 74);
  canvas.label(middle, canvas.text_s, tr(texts::WEB_PAGE), style::muted(), C, 124);
  canvas.label(middle, canvas.text_m, ip.empty() ? tr(texts::NO_ADDRESS) : ip.c_str(), style::text(), C, 172, 320);
  canvas.label(middle, canvas.text_s, ip.empty() ? "" : name.c_str(), style::text(), C, 222, 300);
  this->overlay_.add<RingBottomButton>()->set({.text = style::TEXT_OK});
  this->overlay_.enter();
}

}  // namespace esphome::knob_remote
