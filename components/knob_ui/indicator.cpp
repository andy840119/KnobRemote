#include "indicator.h"

#include <algorithm>

namespace esphome::knob_ui {

// mdi battery-outline, battery-10 to battery-90, battery
static constexpr const char *LEVELS[] = {"\U000F008E", "\U000F007A", "\U000F007B", "\U000F007C",
                                         "\U000F007D", "\U000F007E", "\U000F007F", "\U000F0080",
                                         "\U000F0081", "\U000F0082", "\U000F0079"};
// mdi battery-charging-10 to battery-charging-100
static constexpr const char *CHARGING[] = {"\U000F089C", "\U000F0086", "\U000F0087", "\U000F0088", "\U000F089D",
                                           "\U000F0089", "\U000F089E", "\U000F008A", "\U000F008B", "\U000F0085"};
static constexpr int PERCENT_GAP = 8;

IndicatorBattery::IndicatorBattery(Canvas &canvas, lv_obj_t *parent)
    : canvas_(canvas),
      icon_(canvas.icon(parent, style::INDICATOR_SIZE, "", style::text(), style::C, style::C)),
      text_(canvas.label(parent, canvas.text_s, "", style::text(), style::C, style::C)) {}

void IndicatorBattery::set(const Value &value) {
  this->value_ = value;
  const int tenth = std::clamp((value.level + 5) / 10, 0, 10);
  const lv_color_t color = value.charging || tenth == 10         ? Palette(style::HUE_CHARGED).active
                           : value.level <= style::LOW_BATTERY ? Palette(style::HUE_DANGER).active
                                                                 : style::text();
  lv_label_set_text(this->icon_, value.charging ? CHARGING[std::max(tenth, 1) - 1] : LEVELS[tenth]);
  lv_label_set_text(this->text_, value.percent ? (std::to_string(value.level) + "%").c_str() : "");
  for (lv_obj_t *label : {this->icon_, this->text_})
    lv_obj_set_style_text_color(label, color, 0);
}

void IndicatorBattery::set_shown(bool shown) {
  lv_obj_set_hidden(this->icon_, !shown);
  lv_obj_set_hidden(this->text_, !shown);
}

float IndicatorBattery::icon_width_() const { return style::INDICATOR_SIZE * (this->value_.charging ? 0.8f : 0.5f); }

float IndicatorBattery::width() const {
  if (!this->value_.percent)
    return this->icon_width_();
  return this->icon_width_() + PERCENT_GAP + this->canvas_.text_width(lv_label_get_text(this->text_), this->canvas_.text_s);
}

void IndicatorBattery::place(float left, float y) {
  // The icon that charges has its battery further to the left
  const float icon = left + style::INDICATOR_SIZE * (this->value_.charging ? 0.375f : 0.25f);
  this->canvas_.move_label(this->icon_, this->canvas_.icon_font(style::INDICATOR_SIZE), icon, y);
  const float text = this->canvas_.text_width(lv_label_get_text(this->text_), this->canvas_.text_s);
  this->canvas_.move_label(this->text_, this->canvas_.text_s, left + this->icon_width_() + PERCENT_GAP + text / 2, y);
}

}  // namespace esphome::knob_ui
