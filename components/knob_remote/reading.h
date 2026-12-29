#pragma once

#include <memory>
#include <optional>
#include <string>

#include "config.h"

#include "esphome/components/knob_ui/card.h"
#include "esphome/components/knob_ui/middle.h"
#include "esphome/components/knob_ui/ring.h"

namespace esphome::knob_remote {

/// What a control that can only be read says, in the language of the user
struct Reading {
  std::string icon;          ///< the name of an icon that fits to the state, or empty for the one of the control
  std::string title;         ///< on the card
  std::string number, unit;  ///< for a value
  std::string text;          ///< in its place, for everything else
  std::string short_text;    ///< for the ring of a panel, where there is little room
};
Reading read(const Control &control);

/// The card over a panel with the details of one of these controls. The weather has one card for each day.
class ReadingCard {
 public:
  explicit ReadingCard(knob_ui::Canvas &canvas) : canvas_(canvas) {}
  void setup(lv_obj_t *screen) { this->layer_ = this->canvas_.layer(screen); }

  /// The control has to stay until close()
  void open(const Control &control, int hue, const char *glyph);
  void close();
  bool is_open() const { return this->control_ != nullptr; }
  /// New values
  void refresh(const char *glyph);
  /// Another day is the current one: 1 slides to it as the next one, -1 as the previous one
  void change_day(int direction);
  void flash_limit();
  bool is_inside(int x, int y) const { return knob_ui::ContainerCard::is_inside(this->canvas_, x, y); }

  // The days follow a finger, see knob_ui/drag.h
  void grab();
  void drag(float moved);
  void release();

 protected:
  knob_ui::CarouselSlide::Card day_card_(size_t day) const;

  knob_ui::Canvas &canvas_;
  lv_obj_t *layer_{nullptr};
  const Control *control_{nullptr};
  int hue_{0};
  std::string shown_days_;  ///< what the weather card was made from
  std::unique_ptr<knob_ui::ContainerCard> card_;
  std::unique_ptr<knob_ui::MiddleReading> reading_;
  std::unique_ptr<knob_ui::CarouselSlide> slide_;
  std::unique_ptr<knob_ui::RingPage> ticks_;
};

}  // namespace esphome::knob_remote
