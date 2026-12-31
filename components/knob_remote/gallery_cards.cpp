#include "gallery_cards.h"

#include <algorithm>
#include <iterator>

#include "texts.h"

namespace esphome::knob_remote {

using namespace knob_ui;

static constexpr int HOME_CARDS = 4;

/// The person will decide where everything is. These are the layouts of design/device/home/, and two others.
static std::vector<ContainerInfoCard::Item> home_items(const Canvas &canvas, int card, int hue) {
  using Kind = ContainerInfoCard::Item::Kind;
  auto icon = [&](const char *name, float x, float y, int size, int icon_hue) {
    return ContainerInfoCard::Item{
        .kind = Kind::ICON, .x = x, .y = y, .size = size, .color = Palette(icon_hue).line, .text = canvas.glyph(name)};
  };
  auto text = [](const std::string &words, float y, int size, lv_color_t color, float x = knob_ui::style::C) {
    return ContainerInfoCard::Item{.kind = Kind::TEXT, .x = x, .y = y, .size = size, .color = color, .text = words};
  };
  auto number = [](const char *value, const char *unit, float y, int size) {
    return ContainerInfoCard::Item{.kind = Kind::NUMBER, .y = y, .size = size, .text = value, .unit = unit};
  };
  const lv_color_t muted = knob_ui::style::muted(), white = knob_ui::style::text();
  switch (card) {
    case 0:
      return {icon("lightbulb-on", 180, 95, 56, hue), text(tr(Text::UI_LIBRARY_HOME_BEDROOM_LIGHT), 148, 24, muted),
              number("80", "%", 214, 96), text("4000 K", 283, 24, muted)};
    case 1:
      return {icon("snowflake", 180, 95, 56, 200), text(tr(Text::UI_LIBRARY_HOME_AIR_CONDITIONER), 148, 24, muted),
              number("26", "°C", 214, 96), text(tr(Text::UI_LIBRARY_HOME_NOW, "27.5"), 283, 24, muted)};
    case 2:
      return {icon("movie-open", 180, 128, 96, 280), text(tr(Text::UI_LIBRARY_HOME_MOVIE_MODE), 226, 40, white)};
    default:
      return {text(tr(Text::UI_LIBRARY_HOME_LIVING_ROOM), 92, 24, muted), icon("thermometer", 125, 160, 56, 25),
              text("28°C", 160, 40, white, 208), icon("water-percent", 125, 235, 56, 222),
              text("65%", 235, 40, white, 208)};
  }
}
static constexpr int HOME_HUES[] = {HUE_NONE, 200, 280, 150};  // the first one comes from the web page

struct Day {
  Text name, weather;
  const char *icon;  ///< mdi weather-..., only in the font of 48 px
  int hue;
  const char *degrees, *low, *range;  ///< the first one has the whole range instead of the lowest one
};
static constexpr Day DAYS[] = {
    {Text::UI_LIBRARY_WEATHER_TODAY, Text::UI_LIBRARY_WEATHER_CLOUDY, "\U000F0595", 200, "28", nullptr, "24° / 31°"},
    {Text::UI_LIBRARY_WEATHER_MONDAY, Text::UI_LIBRARY_WEATHER_SUNNY, "\U000F0599", 45, "31", "24", nullptr},
    {Text::UI_LIBRARY_WEATHER_TUESDAY, Text::UI_LIBRARY_WEATHER_RAIN, "\U000F0597", 222, "24", "21", nullptr},
    {Text::UI_LIBRARY_WEATHER_WEDNESDAY, Text::UI_LIBRARY_WEATHER_THUNDERSTORM, "\U000F067E", 280, "26", "22", nullptr},
    {Text::UI_LIBRARY_WEATHER_THURSDAY, Text::UI_LIBRARY_WEATHER_OVERCAST, "\U000F0590", HUE_NONE, "25", "20", nullptr},
};

void GalleryCards::setup(lv_obj_t *screen) {
  this->layer_ = this->canvas_.layer(screen);
  this->shade_.setup(screen);
}

int GalleryCards::count_() const {
  return this->kind_ == Kind::HOME ? HOME_CARDS : this->kind_ == Kind::WEATHER ? std::size(DAYS) : 1;
}

void GalleryCards::show(Kind kind, const Values &values) {
  this->shade_.remove();
  this->pages_ = nullptr;
  this->slide_ = nullptr;
  this->card_ = nullptr;
  lv_obj_clean(this->layer_);
  this->kind_ = kind;
  this->values_ = values;
  if (kind == Kind::NONE)
    return;
  this->current_ = std::min(this->current_, this->count_() - 1);
  lv_obj_t *parent = this->layer_;
  if (kind != Kind::HOME) {
    this->card_ = std::make_unique<ContainerCard>(
        this->canvas_, parent, kind == Kind::WEATHER ? knob_ui::style::bg() : Palette::option(values.hue));
    parent = this->card_->content();
  }
  if (kind == Kind::NUMBER || kind == Kind::TEXT) {
    MiddleReading reading(this->canvas_, parent, MiddleReading::Kind::CARD);  // it has no animations, LVGL keeps the rest
    MiddleReading::Value value{.title = values.text, .icon = this->canvas_.glyph(values.icon), .hue = values.hue};
    if (kind == Kind::NUMBER) {
      value.value = std::to_string(values.level);
      value.unit = "%";
    } else {
      value.text = tr(Text::UI_LIBRARY_CARD_RUNNING);
    }
    reading.set(value);
    return;
  }
  this->slide_ = std::make_unique<CarouselSlide>(
      this->canvas_, parent, kind == Kind::HOME ? CarouselSlide::Kind::INFO : CarouselSlide::Kind::CARD);
  this->show_current_(0);
  this->pages_ = std::make_unique<RingPage>(this->canvas_, parent,
                                           kind == Kind::HOME ? RingPage::Size::SMALL : RingPage::Size::CARD,
                                           RingPage::Side::BOTTOM);
  this->pages_->set(this->count_(), this->current_);
}

CarouselSlide::Card GalleryCards::slide_card_(int index) {
  if (this->kind_ == Kind::HOME) {
    const int hue = index == 0 ? this->values_.hue : HOME_HUES[index];
    auto build = [this, index, hue](lv_obj_t *card) {
      ContainerInfoCard(this->canvas_, card, home_items(this->canvas_, index, hue));
    };
    return {build, Palette(hue).inactive};
  }
  const Day &day = DAYS[index];
  auto build = [this, &day](lv_obj_t *card) {
    MiddleReading(this->canvas_, card, MiddleReading::Kind::DAY)
        .set({.title = tr(day.name),
              .icon = day.icon,
              .hue = day.hue,
              .value = day.degrees,
              .unit = "°",
              .text = std::string(tr(day.weather)) + "    " +
                      (day.low != nullptr ? tr(Text::UI_LIBRARY_WEATHER_LOW, day.low) : day.range)});
  };
  return {build, Palette::option(day.hue)};
}

void GalleryCards::show_current_(int direction) {
  const CarouselSlide::Card card = this->slide_card_(this->current_);
  this->slide_->show(card.build, card.color, direction);
}

void GalleryCards::grab() {
  if (this->slide_ != nullptr)
    this->slide_->grab();
}

void GalleryCards::drag(float moved) {
  if (this->slide_ == nullptr)
    return;
  this->slide_->drag(moved, [this](int step) -> std::optional<CarouselSlide::Card> {
    const int index = this->current_ + step;
    if (index < 0 || index >= this->count_())
      return {};
    return this->slide_card_(index);
  });
}

void GalleryCards::release() {
  if (this->slide_ != nullptr)
    this->slide_->release();
}

bool GalleryCards::move(int steps) {
  if (this->slide_ == nullptr)
    return true;
  const int wanted = this->current_ + steps, next = std::clamp(wanted, 0, this->count_() - 1);
  if (next != this->current_) {
    const int direction = next > this->current_ ? 1 : -1;
    this->current_ = next;
    this->show_current_(direction);
    this->pages_->move_to(next);
  }
  if (next != wanted)
    this->pages_->flash_limit();
  return next == wanted;
}

// ---------------- Shade ----------------

static const char *sound_text(bool on) { return tr(on ? Text::UI_LIBRARY_ON_SHORT : Text::UI_LIBRARY_OFF_SHORT); }
static constexpr int SOUND = 1;  // its place in the shade

void GalleryCards::open_shade(const Values &values) {
  this->shade_.open({{.text = "70%", .hue = 45, .icon = this->canvas_.glyph("brightness-6")},
                     {.text = sound_text(this->sound_), .hue = 200, .icon = "\U000F057E"},  // mdi volume-high
                     {.text = "05:00", .hue = 210, .icon = this->canvas_.glyph("timer-outline")}},
                    this->shade_current_);
  this->shade_.set_time("14:30");
  this->set_battery(values);
}

void GalleryCards::set_battery(const Values &values) {
  const IndicatorBattery::Value battery{.level = values.level, .charging = values.charging};
  this->shade_.set_battery(&battery);
}

bool GalleryCards::move_shade(int steps) {
  const int wanted = this->shade_current_ + steps, next = std::clamp(wanted, 0, 2);
  if (next != this->shade_current_) {
    this->shade_current_ = next;
    this->shade_.move_to(next);
  }
  if (next != wanted)
    this->shade_.flash_limit();
  return next == wanted;
}

void GalleryCards::tap_shade() {
  if (this->shade_current_ != SOUND)
    return;
  this->sound_ = !this->sound_;
  this->shade_.set_text(SOUND, sound_text(this->sound_));
}

}  // namespace esphome::knob_remote
