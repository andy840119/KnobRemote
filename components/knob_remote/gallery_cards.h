#pragma once

#include <functional>
#include <memory>
#include <string>

#include "esphome/components/knob_ui/card.h"
#include "esphome/components/knob_ui/middle.h"
#include "esphome/components/knob_ui/ring.h"
#include "esphome/components/knob_ui/shade.h"

namespace esphome::knob_remote {

/// The part of the preview with cards: Home, its shade, the weather, and a card that can only be read. The values are
/// examples; only the ones in Values come from the web page.
class GalleryCards {
 public:
  enum class Kind : uint8_t { NONE, NUMBER, TEXT, WEATHER, HOME };
  struct Values {
    int hue;
    std::string text, icon;  ///< the icon as a name
    int level;               ///< percent. In the shade, of the battery.
    bool charging;
  };

  explicit GalleryCards(knob_ui::Canvas &canvas) : canvas_(canvas), shade_(canvas) {}

  void setup(lv_obj_t *screen);
  /// The one that was there before is removed. Home and the weather stay at the card that was shown last.
  void show(Kind kind, const Values &values);
  /// Starts at the first card again
  void reset() { this->current_ = 0; }
  int current() const { return this->current_; }

  /// To another card. False at the end, where the ticks turn red.
  bool move(int steps);
  /// Follow a finger, see knob_ui/drag.h
  void grab();
  void drag(float moved);
  void release();

  void open_shade(const Values &values);
  knob_ui::ContainerShade &shade() { return this->shade_; }
  void close_shade() { this->shade_.close(); }
  bool is_shade_open() const { return this->shade_.is_open(); }
  void set_battery(const Values &values);
  /// To another item. False at the end.
  bool move_shade(int steps);
  int shade_current() const { return this->shade_current_; }
  /// The sound is switched at once, the other items would open a screen
  void tap_shade();
  knob_ui::ShadePart shade_part_at(int x, int y) const { return this->shade_.part_at(x, y); }

 protected:
  int count_() const;
  knob_ui::CarouselSlide::Card slide_card_(int index);
  void show_current_(int direction);

  knob_ui::Canvas &canvas_;
  lv_obj_t *layer_{nullptr};
  Kind kind_{Kind::NONE};
  Values values_{};
  int current_{0}, shade_current_{0};
  bool sound_{true};
  std::unique_ptr<knob_ui::ContainerCard> card_;
  std::unique_ptr<knob_ui::CarouselSlide> slide_;
  std::unique_ptr<knob_ui::RingPage> pages_;
  knob_ui::ContainerShade shade_;
};

}  // namespace esphome::knob_remote
