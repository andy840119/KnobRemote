#include "ui.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace esphome::knob_remote {

using style::C;

void Ui::setup(lv_obj_t *screen) {
  lv_obj_set_style_bg_color(screen, style::bg(), 0);
  lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
  this->base_ = this->canvas_.layer(screen);
}

// ---------------- Tests ----------------

void Ui::show_tab(Tab tab, const std::string &url) {
  lv_obj_clean(this->base_);
  this->tab_ = tab;
  this->view_ = {};
  View &view = this->view_;
  if (tab == Tab::SCREEN)
    return;  // show_pattern() fills the whole screen

  if (tab == Tab::KNOB) {
    this->canvas_.circle_line(this->base_, style::ARC_R, style::ARC_W, style::track());
    view.pointer = this->canvas_.arc(this->base_, 0, 1, style::ARC_R, style::POINTER_W, style::text());
  } else if (tab == Tab::BATTERY) {
    this->canvas_.circle_line(this->base_, style::ARC_R, style::ARC_W, style::track());
    view.pointer = this->canvas_.arc(this->base_, 0, 1, style::ARC_R, style::ARC_W, style::finger());
  } else if (tab == Tab::MICROPHONE) {
    // One meter on each side. Both fill from the bottom.
    for (const int middle : {270, 90})
      this->canvas_.arc(this->base_, middle - style::METER_DEG / 2.0f, middle + style::METER_DEG / 2.0f, style::ARC_R,
                 style::ARC_W, style::track());
    for (lv_obj_t *&meter : view.meters) {
      meter = this->canvas_.arc(this->base_, 0, 1, style::ARC_R, style::ARC_W, style::finger());
      lv_obj_set_hidden(meter, true);
    }
  }

  this->canvas_.label(this->base_, this->canvas_.text_s, style::TEXT_TABS[static_cast<uint8_t>(tab)], style::muted(), C, 82);
  lv_obj_t *address = this->canvas_.label(this->base_, this->canvas_.text_s, url.c_str(), style::muted(), C, 272, 212);
  lv_label_set_long_mode(address, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);

  if (tab == Tab::KNOB || tab == Tab::MICROPHONE) {
    view.left = this->canvas_.label(this->base_, this->canvas_.text_s, "", style::text(), C - 60, 236);
    view.right = this->canvas_.label(this->base_, this->canvas_.text_s, "", style::text(), C + 60, 236);
  }
  if (tab == Tab::KNOB || tab == Tab::MICROPHONE || tab == Tab::LIGHTS || tab == Tab::BATTERY)
    view.number = this->canvas_.label(this->base_, this->canvas_.number_xl, "", style::text(), C, 162);
  if (tab != Tab::KNOB) {
    const char *text = tab == Tab::TOUCH ? style::TEXT_TOUCH : tab == Tab::LIGHTS ? "" : style::TEXT_ON_PAGE;
    view.message = this->canvas_.label(this->base_, this->canvas_.text_s, text, style::text(), C, C);
  }
  if (tab == Tab::TOUCH) {
    view.finger = this->canvas_.circle(this->base_, C, C, 20, style::finger());
    lv_obj_set_hidden(view.finger, true);
  }
}

void Ui::set_message(Tab tab, const char *text) {
  if (tab != this->tab_ || this->view_.message == nullptr)
    return;
  lv_label_set_text(this->view_.message, text);
  this->canvas_.move_label(this->view_.message, this->canvas_.text_s, C, C);
}

void Ui::set_number_(int number) {
  lv_label_set_text_fmt(this->view_.number, "%d", number);
  this->canvas_.move_label(this->view_.number, this->canvas_.number_xl, C, 162);
}

void Ui::set_sides_(int left, int right) {
  lv_label_set_text_fmt(this->view_.left, "%s %d", style::TEXT_LEFT, left);
  lv_label_set_text_fmt(this->view_.right, "%s %d", style::TEXT_RIGHT, right);
  this->canvas_.move_label(this->view_.left, this->canvas_.text_s, C - 60, 236);
  this->canvas_.move_label(this->view_.right, this->canvas_.text_s, C + 60, 236);
}

/// The pointer goes around with the knob
void Ui::refresh_knob(const DeviceTest &test) {
  if (this->tab_ != Tab::KNOB)
    return;
  const int steps = test.steps_per_turn();
  const float angle = 360.0f * ((test.position() % steps + steps) % steps) / steps;
  this->canvas_.set_angles(this->view_.pointer, angle - style::POINTER_DEG / 2.0f, angle + style::POINTER_DEG / 2.0f);
  this->set_number_(test.position());
  this->set_sides_(test.steps_left(), test.steps_right());
}

/// A dot follows the finger. Only its place is drawn again, so it can follow without delay.
void Ui::refresh_finger(const DeviceTest &test) {
  if (this->tab_ != Tab::TOUCH)
    return;
  lv_obj_t *finger = this->view_.finger;
  lv_obj_set_hidden(finger, !test.touch().down);
  float x, y;
  this->canvas_.to_design(test.touch().x, test.touch().y, x, y);
  lv_obj_align(finger, LV_ALIGN_CENTER, this->canvas_.px(x - C), this->canvas_.px(y - C));
}

/// The patterns that do not move. They are drawn directly, because they have hundreds of parts.
void Ui::draw_pattern(lv_event_t *event) {
  const auto pattern = static_cast<DisplayTest::Pattern>(reinterpret_cast<uintptr_t>(lv_event_get_user_data(event)));
  lv_layer_t *layer = lv_event_get_layer(event);
  lv_area_t screen;
  lv_obj_get_coords(lv_event_get_current_target_obj(event), &screen);
  const int size = lv_area_get_width(&screen);
  lv_draw_rect_dsc_t rect;
  lv_draw_rect_dsc_init(&rect);
  auto draw = [&](int x, int y, int width, int height, lv_color_t color) {
    const lv_area_t area{screen.x1 + x, screen.y1 + y, screen.x1 + x + width - 1, screen.y1 + y + height - 1};
    rect.bg_color = color;
    lv_draw_rect(layer, &rect, &area);
  };
  switch (pattern) {
    case DisplayTest::Pattern::CHECKER: {
      const int field = size / 18;
      for (int y = 0; y * field < size; y++) {
        for (int x = y % 2; x * field < size; x += 2)
          draw(x * field, y * field, field, field, style::text());
      }
      break;
    }
    case DisplayTest::Pattern::LINES:
      // Every second row in the upper half, every second column in the lower half
      for (int i = 0; i < size / 2; i += 2)
        draw(0, i, size, 1, style::text());
      for (int i = 0; i < size; i += 2)
        draw(i, size / 2, 1, size - size / 2, style::text());
      break;
    case DisplayTest::Pattern::GRADIENT: {
      static constexpr int STEPS = 128;
      for (int band = 0; band < 4; band++) {
        for (int i = 0; i < STEPS; i++) {
          const uint8_t value = i * 255 / (STEPS - 1);
          const int left = i * size / STEPS, top = band * size / 4;
          draw(left, top, (i + 1) * size / STEPS - left, (band + 1) * size / 4 - top,
               lv_color_make(band == 0 || band == 3 ? value : 0, band == 1 || band == 3 ? value : 0,
                             band >= 2 ? value : 0));
        }
      }
      break;
    }
    case DisplayTest::Pattern::RED:
      draw(0, 0, size, size, lv_color_hex(0xFF0000));
      break;
    case DisplayTest::Pattern::GREEN:
      draw(0, 0, size, size, lv_color_hex(0x00FF00));
      break;
    case DisplayTest::Pattern::BLUE:
      draw(0, 0, size, size, lv_color_hex(0x0000FF));
      break;
    case DisplayTest::Pattern::WHITE:
      draw(0, 0, size, size, lv_color_hex(0xFFFFFF));
      break;
    default:
      break;  // black
  }
}

void Ui::show_pattern(const DisplayTest &test) {
  if (this->tab_ != Tab::SCREEN)
    return;
  lv_obj_clean(this->base_);
  this->view_ = {};
  View &view = this->view_;
  if (test.pattern() == DisplayTest::Pattern::INDICATOR) {
    // The same as in the test of the knob
    this->canvas_.circle_line(this->base_, style::ARC_R, style::ARC_W, style::track());
    view.pointer = this->canvas_.arc(this->base_, 0, 1, style::ARC_R, style::POINTER_W, style::text());
    view.number = this->canvas_.label(this->base_, this->canvas_.number_xl, "", style::text(), C, 162);
  } else if (test.is_moving()) {
    view.bar = lv_obj_create(this->base_);
    lv_obj_remove_style_all(view.bar);
    lv_obj_set_style_bg_color(view.bar, style::text(), 0);
    lv_obj_set_style_bg_opa(view.bar, LV_OPA_COVER, 0);
    const bool sideways = test.pattern() == DisplayTest::Pattern::BAR_X;
    lv_obj_set_size(view.bar, sideways ? this->canvas_.px(style::BAR_W) : this->canvas_.size(),
                    sideways ? this->canvas_.size() : this->canvas_.px(style::BAR_W));
  } else {
    lv_obj_t *canvas = this->canvas_.layer(this->base_);
    lv_obj_add_event_cb(canvas, Ui::draw_pattern, LV_EVENT_DRAW_MAIN,
                        reinterpret_cast<void *>(static_cast<uintptr_t>(test.pattern())));
  }
  if (test.is_moving()) {
    view.fps = this->canvas_.label(this->base_, this->canvas_.text_s, "", style::text(), C, 272);
    lv_obj_set_style_bg_color(view.fps, style::bg(), 0);  // stays readable while the bar is behind it
    lv_obj_set_style_bg_opa(view.fps, LV_OPA_COVER, 0);
    lv_obj_set_hidden(view.fps, true);
  }
  this->refresh_pattern(test, true);
}

void Ui::set_fps(int fps) {
  lv_obj_t *label = this->view_.fps;
  if (label == nullptr)
    return;
  lv_obj_set_hidden(label, fps < 0);
  lv_label_set_text_fmt(label, "%d fps", fps);
  this->canvas_.move_label(label, this->canvas_.text_s, C, 272);
}

void Ui::refresh_pattern(const DisplayTest &test, bool whole) {
  if (this->tab_ != Tab::SCREEN)
    return;
  if (this->view_.pointer != nullptr) {
    const float angle = 360.0f * test.place();
    this->canvas_.set_angles(this->view_.pointer, angle - style::POINTER_DEG / 2.0f, angle + style::POINTER_DEG / 2.0f);
    this->set_number_(std::lround(angle) % 360);
  }
  if (this->view_.bar != nullptr) {
    // Comes in on one side and leaves on the other
    const int at = this->canvas_.px(test.place() * (style::CANVAS + style::BAR_W) - style::BAR_W);
    const bool sideways = test.pattern() == DisplayTest::Pattern::BAR_X;
    lv_obj_set_pos(this->view_.bar, sideways ? at : 0, sideways ? 0 : at);
  }
  if (whole)
    lv_obj_invalidate(this->base_);
}

/// The number is the louder of the two, in dB
void Ui::refresh_microphones(const Microphones &microphones) {
  if (this->tab_ != Tab::MICROPHONE)
    return;
  const bool running = microphones.state() == Microphones::State::RUNNING;
  lv_obj_set_hidden(this->view_.number, !running);
  lv_obj_set_hidden(this->view_.left, !running);
  lv_obj_set_hidden(this->view_.right, !running);
  this->set_message(Tab::MICROPHONE, running ? ""
                                     : microphones.state() == Microphones::State::FAILED ? style::TEXT_MIC_FAILED
                                                                                         : style::TEXT_MIC_STARTING);
  const float left = microphones.level(0), right = microphones.level(1);
  if (running) {
    this->set_number_(std::lround(std::max(left, right)));
    this->set_sides_(std::lround(left), std::lround(right));
  }
  for (int i = 0; i < 2; i++) {
    const float part = 1.0f - microphones.level(i) / Microphones::SILENCE_DB;
    const float length = running ? part * style::METER_DEG : 0;
    lv_obj_set_hidden(this->view_.meters[i], length < 1);
    const float half = style::METER_DEG / 2.0f;
    if (i == 0) {
      this->canvas_.set_angles(this->view_.meters[i], 270 - half, 270 - half + length);
    } else {
      this->canvas_.set_angles(this->view_.meters[i], 90 + half - length, 90 + half);
    }
  }
}

/// The ring shows how full the battery is
void Ui::refresh_battery(const Battery &battery) {
  if (this->tab_ != Tab::BATTERY)
    return;
  View &view = this->view_;
  const Battery::State state = battery.state();
  const bool known = state != Battery::State::UNKNOWN, on_battery = state == Battery::State::BATTERY;
  lv_obj_set_hidden(view.number, !known);
  if (known) {
    char text[16];
    snprintf(text, sizeof(text), "%.2f", battery.voltage());
    lv_label_set_text(view.number, text);
    this->canvas_.move_label(view.number, this->canvas_.number_xl, C, 162);
  }
  if (on_battery) {
    lv_label_set_text_fmt(view.message, "%s %d%%", style::TEXT_ABOUT, battery.percent());
  } else {
    lv_label_set_text(view.message, style::TEXT_BATTERY[static_cast<uint8_t>(state)]);
  }
  this->canvas_.move_label(view.message, this->canvas_.text_s, C, 236);
  const float angle = battery.percent() * 3.59f;  // not 360, because an arc cannot end where it starts
  lv_obj_set_hidden(view.pointer, !on_battery || angle < 1);
  this->canvas_.set_angles(view.pointer, 0, angle);
}

/// Shows each LED where it is on the real ring
void Ui::refresh_lights(const Lights &lights) {
  if (this->tab_ != Tab::LIGHTS)
    return;
  const auto &colors = lights.colors();
  std::vector<lv_obj_t *> &circles = this->view_.lights;
  while (circles.size() < colors.size()) {
    const float angle = 6.2831853f * circles.size() / colors.size();
    circles.push_back(this->canvas_.circle(this->base_, C + style::LIGHT_R * std::sin(angle),
                                    C - style::LIGHT_R * std::cos(angle), style::LIGHT_SIZE_R, style::track()));
  }
  for (size_t i = 0; i < colors.size(); i++) {
    const Color &color = colors[i];
    const bool on = color.r != 0 || color.g != 0 || color.b != 0;
    lv_obj_set_style_bg_color(circles[i], on ? lv_color_make(color.r, color.g, color.b) : style::track(), 0);
  }
  const bool one = lights.mode() == Lights::Mode::ONE_BY_ONE;
  lv_obj_set_hidden(this->view_.number, !one);
  if (one)
    this->set_number_(lights.current() + 1);
  this->set_message(Tab::LIGHTS, style::TEXT_LIGHTS[static_cast<uint8_t>(lights.mode())]);
}

}  // namespace esphome::knob_remote
