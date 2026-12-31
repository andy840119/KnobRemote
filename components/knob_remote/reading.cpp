#include "reading.h"

#include <cstdlib>

#include "states.h"
#include "texts.h"

namespace esphome::knob_remote {

using namespace knob_ui;

static bool is_number(const std::string &text) {
  char *end;
  std::strtod(text.c_str(), &end);
  // "nan" and "inf" are numbers for strtod
  return !text.empty() && *end == '\0' && text.find_first_of("0123456789") != std::string::npos;
}

static std::string with_degrees(const std::string &number) { return number.empty() ? "" : number + "°"; }

Reading read(const Control &control) {
  const std::string domain = entity_domain(control.entity);
  const std::string &unit = control.unit.empty() ? control.ha_unit : control.unit;
  Reading reading{.title = control.title()};
  if (const char *icon = state_icon(domain, control.device_class, control.state))
    reading.icon = icon;
  if (control.type == ControlType::WEATHER) {
    const WeatherDay &today = control.days.front();
    reading.number = today.high;
    reading.unit = "°";
    reading.text = translate_state(domain, "", today.condition);
    reading.short_text = today.high.empty() ? reading.text : with_degrees(today.high);
    if (today.high.empty())
      reading.unit.clear();
    return reading;
  }
  if (control.type == ControlType::EVENT) {
    const bool happened = control.happened_at != 0;
    reading.text = happened ? translate_state(domain, "", control.state) : translate_state("", "", "unknown");
    // The name is on the panel, and the time says more
    reading.title = happened ? time_ago(control.seconds_ago, false) : control.title();
    reading.short_text = happened ? time_ago(control.seconds_ago, true) : reading.text;
    return reading;
  }
  if (is_number(control.state)) {
    reading.number = round_text(control.state, control.decimals);
    reading.unit = unit;
    reading.short_text = reading.number + (unit == "%" ? "%" : unit.starts_with("°") ? "°" : "");
    return reading;
  }
  reading.text = control.state.empty() ? translate_state("", "", "unknown")
                                       : translate_state(domain, control.device_class, control.state);
  reading.short_text = reading.text;
  return reading;
}

// ---------------- Card ----------------

/// The days in one text, to see whether something is new
static std::string days_key(const Control &control) {
  std::string key;
  for (const auto &day : control.days)
    key += std::to_string(day.offset) + day.condition + "," + day.high + "," + day.low + ";";
  return key;
}

static int hue_of(const WeatherDay &day) { return day.condition.empty() ? HUE_NONE : weather_of(day.condition).hue; }

void ReadingCard::open(const Control &control, int hue, const char *glyph) {
  this->close();
  this->control_ = &control;
  this->hue_ = hue;
  const bool weather = control.type == ControlType::WEATHER;
  this->card_ = std::make_unique<ContainerCard>(this->canvas_, this->layer_,
                                                weather ? knob_ui::style::bg() : Palette::option(hue));
  if (weather) {
    this->shown_days_ = days_key(control);
    this->slide_ =
        std::make_unique<CarouselSlide>(this->canvas_, this->card_->content(), CarouselSlide::Kind::CARD);
    this->ticks_ = std::make_unique<RingPage>(this->canvas_, this->card_->content(), RingPage::Size::CARD,
                                              RingPage::Side::BOTTOM);
    this->ticks_->set(control.days.size(), control.day);
    this->change_day(0);
    return;
  }
  this->reading_ =
      std::make_unique<MiddleReading>(this->canvas_, this->card_->content(), MiddleReading::Kind::CARD);
  this->refresh(glyph);
}

void ReadingCard::close() {
  if (this->control_ == nullptr)
    return;
  this->control_ = nullptr;
  this->ticks_ = nullptr;
  this->slide_ = nullptr;
  this->reading_ = nullptr;
  this->card_ = nullptr;
  lv_obj_clean(this->layer_);
}

void ReadingCard::refresh(const char *glyph) {
  if (this->control_ == nullptr)
    return;
  if (this->slide_ != nullptr) {
    if (days_key(*this->control_) != this->shown_days_)
      this->open(*this->control_, this->hue_, glyph);
    return;
  }
  const Reading reading = read(*this->control_);
  this->reading_->set({.title = reading.title,
                       .icon = glyph,
                       .hue = this->hue_,
                       .value = reading.number,
                       .unit = reading.unit,
                       .text = reading.number.empty() ? reading.text : ""});
}

static constexpr Text WEEKDAYS[] = {Text::WEATHER_SUNDAY,    Text::WEATHER_MONDAY,   Text::WEATHER_TUESDAY,
                                    Text::WEATHER_WEDNESDAY, Text::WEATHER_THURSDAY, Text::WEATHER_FRIDAY,
                                    Text::WEATHER_SATURDAY};

CarouselSlide::Card ReadingCard::day_card_(size_t index) const {
  const WeatherDay &day = this->control_->days[index];
  auto build = [this, &day](lv_obj_t *card) {
    std::string text = translate_state("weather", "", day.condition);
    if (!day.low.empty())
      text += "    " + tr(Text::WEATHER_LOW, day.low);
    MiddleReading(this->canvas_, card, MiddleReading::Kind::DAY)  // it has no animations, so LVGL keeps the rest
        .set({.title = day.offset == 0 ? tr(Text::WEATHER_TODAY) : tr(WEEKDAYS[day.weekday]),
              .icon = this->canvas_.glyph(weather_of(day.condition).icon),
              .hue = hue_of(day),
              .value = day.high,
              .unit = day.high.empty() ? "" : "°",
              .text = text});
  };
  return {build, Palette::option(hue_of(day))};
}

void ReadingCard::change_day(int direction) {
  if (this->slide_ == nullptr)
    return;
  const CarouselSlide::Card card = this->day_card_(this->control_->day);
  this->slide_->show(card.build, card.color, direction);
  if (direction != 0)
    this->ticks_->move_to(this->control_->day);
}

void ReadingCard::flash_limit() {
  if (this->ticks_ != nullptr)
    this->ticks_->flash_limit();
}

void ReadingCard::grab() {
  if (this->slide_ != nullptr)
    this->slide_->grab();
}

void ReadingCard::drag(float moved) {
  if (this->slide_ == nullptr)
    return;
  this->slide_->drag(moved, [this](int step) -> std::optional<CarouselSlide::Card> {
    const int day = static_cast<int>(this->control_->day) + step;
    if (day < 0 || day >= static_cast<int>(this->control_->days.size()))
      return {};
    return this->day_card_(day);
  });
}

void ReadingCard::release() {
  if (this->slide_ != nullptr)
    this->slide_->release();
}

}  // namespace esphome::knob_remote
