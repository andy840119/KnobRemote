#include "ui.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "texts.h"

namespace esphome::knob_remote {

static constexpr Text TITLES[TABS] = {
    Text::HARDWARE_TEST_TABS_KNOB,      Text::HARDWARE_TEST_TABS_TOUCH,   Text::HARDWARE_TEST_TABS_DISPLAY,
    Text::HARDWARE_TEST_TABS_VIBRATION, Text::HARDWARE_TEST_TABS_SPEAKER, Text::HARDWARE_TEST_TABS_MICROPHONE,
    Text::HARDWARE_TEST_TABS_LIGHTS,    Text::HARDWARE_TEST_TABS_BATTERY, Text::HARDWARE_TEST_TABS_SD_CARD};  // as Tab

using style::C;

void Ui::setup(lv_obj_t *screen) {
  lv_obj_set_style_bg_color(screen, style::bg(), 0);
  lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
  this->base_ = this->canvas_.layer(screen);
  this->overlay_.setup(this->base_);
}

// ---------------- Tests ----------------

static constexpr int HUE = style::HUE_SYSTEM;

void Ui::clear_() {
  this->view_ = {};
  this->reading_ = {};
  this->overlay_.open(true);
  this->overlay_.hide_background();
  this->overlay_.show();
}

void Ui::show_tab(Tab tab, const std::string &url) {
  this->clear_();
  this->tab_ = tab;
  View &view = this->view_;
  if (tab == Tab::SCREEN)
    return;  // show_pattern() fills the whole screen

  if (tab == Tab::KNOB)
    view.rotation = this->overlay_.add<knob_ui::RingRotation>(HUE);
  if (tab == Tab::BATTERY)
    view.progress = this->overlay_.add<knob_ui::RingProgress>(HUE, true);
  if (tab == Tab::MICROPHONE)
    view.meters = this->overlay_.add<knob_ui::RingMeters>(HUE);
  view.reading = this->overlay_.add<knob_ui::MiddleReading>();
  this->reading_.title = tr(TITLES[static_cast<uint8_t>(tab)]);
  this->reading_.footer = url;
  if (tab != Tab::KNOB && tab != Tab::LIGHTS)
    this->reading_.text = tr(tab == Tab::TOUCH ? Text::HARDWARE_TEST_TOUCH_START : Text::HARDWARE_TEST_USE_WEB_PAGE);
  this->show_reading_();
  if (tab == Tab::TOUCH) {
    view.finger = this->canvas_.circle(this->overlay_.front(), C, C, 20, knob_ui::Palette(HUE).line);
    lv_obj_set_hidden(view.finger, true);
  }
}

void Ui::show_reading_() {
  if (this->view_.reading != nullptr)
    this->view_.reading->set(this->reading_);
}

void Ui::set_message(Tab tab, const char *text) {
  if (tab != this->tab_)
    return;
  this->reading_.text = text;
  this->show_reading_();
}

/// The pointer goes around with the knob
void Ui::refresh_knob(const DeviceTest &test) {
  if (this->tab_ != Tab::KNOB)
    return;
  const int steps = test.steps_per_turn();
  this->view_.rotation->set(360.0f * ((test.position() % steps + steps) % steps) / steps);
  this->reading_.value = std::to_string(test.position());
  this->reading_.left = tr(Text::COMMON_LEFT, test.steps_left());
  this->reading_.right = tr(Text::COMMON_RIGHT, test.steps_right());
  this->show_reading_();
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
  this->clear_();
  View &view = this->view_;
  lv_obj_t *front = this->overlay_.front();
  if (test.pattern() == DisplayTest::Pattern::INDICATOR) {
    // The same as in the test of the knob
    view.rotation = this->overlay_.add<knob_ui::RingRotation>(HUE);
    view.reading = this->overlay_.add<knob_ui::MiddleReading>();
  } else if (test.is_moving()) {
    view.bar = lv_obj_create(front);
    lv_obj_remove_style_all(view.bar);
    lv_obj_set_style_bg_color(view.bar, style::text(), 0);
    lv_obj_set_style_bg_opa(view.bar, LV_OPA_COVER, 0);
    const bool sideways = test.pattern() == DisplayTest::Pattern::BAR_X;
    const int width = this->canvas_.px(style::BAR_W), size = this->canvas_.size();
    lv_obj_set_size(view.bar, sideways ? width : size, sideways ? size : width);
  } else {
    lv_obj_add_event_cb(this->canvas_.layer(front), Ui::draw_pattern, LV_EVENT_DRAW_MAIN,
                        reinterpret_cast<void *>(static_cast<uintptr_t>(test.pattern())));
  }
  if (test.is_moving()) {
    view.fps = this->canvas_.label(front, this->canvas_.text_s, "", style::text(), C, 272);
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
  this->canvas_.set_text(label, this->canvas_.text_s, std::to_string(fps) + " fps", C, 272);
}

void Ui::refresh_pattern(const DisplayTest &test, bool whole) {
  if (this->tab_ != Tab::SCREEN)
    return;
  if (this->view_.rotation != nullptr) {
    const float angle = 360.0f * test.place();
    this->view_.rotation->set(angle, true);
    this->reading_.value = std::to_string(std::lround(angle) % 360);
    this->show_reading_();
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
  const float left = microphones.level(0), right = microphones.level(1);
  const Microphones::State state = microphones.state();
  if (state == Microphones::State::RUNNING) {
    this->reading_.value = std::to_string(std::lround(std::max(left, right)));
    this->reading_.left = tr(Text::COMMON_LEFT, std::lround(left));
    this->reading_.right = tr(Text::COMMON_RIGHT, std::lround(right));
    this->reading_.text = "";
    this->view_.meters->set(1 - left / Microphones::SILENCE_DB, 1 - right / Microphones::SILENCE_DB);
  } else {
    this->reading_.value = this->reading_.left = this->reading_.right = "";
    this->reading_.text = tr(state == Microphones::State::FAILED ? Text::HARDWARE_TEST_MICROPHONE_FAILED
                                                                 : Text::HARDWARE_TEST_MICROPHONE_STARTING);
    this->view_.meters->set(0, 0);
  }
  this->show_reading_();
}

/// The ring shows how full the battery is
void Ui::refresh_battery(const Battery &battery, const BatteryCalibration &calibration) {
  if (this->tab_ != Tab::BATTERY)
    return;
  const Battery::State state = battery.state();
  const bool on_battery = state == Battery::State::BATTERY;
  char voltage[16];
  snprintf(voltage, sizeof(voltage), "%.2f", battery.voltage());
  this->reading_.value = state == Battery::State::UNKNOWN ? "" : voltage;
  this->reading_.text = on_battery                     ? tr(Text::HARDWARE_TEST_BATTERY_ABOUT, battery.percent())
                        : state == Battery::State::USB ? tr(Text::HARDWARE_TEST_BATTERY_USB)
                        : state == Battery::State::IMPLAUSIBLE ? tr(Text::HARDWARE_TEST_BATTERY_IMPLAUSIBLE)
                                                               : tr(Text::HARDWARE_TEST_BATTERY_MEASURING);
  if (calibration.state() == BatteryCalibration::State::CHARGING)
    this->reading_.text = tr(Text::HARDWARE_TEST_BATTERY_UNPLUG);
  if (calibration.state() == BatteryCalibration::State::DISCHARGING) {
    char time[16];
    snprintf(time, sizeof(time), "%u:%02u", static_cast<unsigned>(calibration.seconds() / 3600),
             static_cast<unsigned>(calibration.seconds() / 60 % 60));
    this->reading_.text = tr(Text::HARDWARE_TEST_BATTERY_CALIBRATING, std::string(time));
  }
  this->show_reading_();
  this->view_.progress->set(on_battery ? battery.percent() / 100.0f : 0);
}

/// Only a text. The size of the card is on the web page.
void Ui::refresh_sd_card(const SdCard &sd_card) {
  static constexpr Text STATES[] = {Text::HARDWARE_TEST_USE_WEB_PAGE, Text::HARDWARE_TEST_SD_CARD_TESTING,
                                    Text::HARDWARE_TEST_SD_CARD_PASSED};  // as State
  static constexpr Text ERRORS[] = {Text::HARDWARE_TEST_SD_CARD_NO_CARD, Text::HARDWARE_TEST_SD_CARD_CARD,
                                    Text::HARDWARE_TEST_SD_CARD_FORMAT,  Text::HARDWARE_TEST_SD_CARD_WRITE,
                                    Text::HARDWARE_TEST_SD_CARD_READ,    Text::HARDWARE_TEST_SD_CARD_CONTENT,
                                    Text::HARDWARE_TEST_SD_CARD_REMOVE};  // as SdError, without NONE
  const SdCard::State state = sd_card.state();
  this->set_message(Tab::SD_CARD, tr(state == SdCard::State::FAILED ? ERRORS[static_cast<uint8_t>(sd_card.error()) - 1]
                                                                    : STATES[static_cast<uint8_t>(state)]));
}

/// Shows each LED where it is on the real ring
void Ui::refresh_lights(const Lights &lights) {
  static constexpr Text COLORS[] = {Text::COMMON_OFF, Text::HARDWARE_TEST_LIGHTS_RED, Text::HARDWARE_TEST_LIGHTS_GREEN,
                                    Text::HARDWARE_TEST_LIGHTS_BLUE, Text::HARDWARE_TEST_LIGHTS_WHITE};  // as Mode
  if (this->tab_ != Tab::LIGHTS)
    return;
  const auto &colors = lights.colors();
  if (this->view_.lights == nullptr && !colors.empty())
    this->view_.lights = this->overlay_.add<knob_ui::RingLights>(HUE, static_cast<int>(colors.size()));
  for (size_t i = 0; i < colors.size(); i++) {
    const Color &color = colors[i];
    this->view_.lights->set(i, color.r != 0 || color.g != 0 || color.b != 0, lv_color_make(color.r, color.g, color.b));
  }
  this->reading_.value = lights.mode() == Lights::Mode::ONE_BY_ONE ? std::to_string(lights.current() + 1) : "";
  this->set_message(Tab::LIGHTS,
                    lights.mode() == Lights::Mode::ONE_BY_ONE ? "" : tr(COLORS[static_cast<uint8_t>(lights.mode())]));
}

}  // namespace esphome::knob_remote
