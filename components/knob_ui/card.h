#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "canvas.h"
#include "pixels.h"

// Cards, and how they slide. See container/info-card, container/card and carousel/slide in design/device/ui-library/

namespace esphome::knob_ui {

/// container-info-card: what Home shows for one page. The person decides where everything is, so there is no layout.
class ContainerInfoCard {
 public:
  struct Item {
    enum class Kind : uint8_t {
      ICON,    ///< `text` is the character itself, see Canvas::glyph()
      TEXT,
      NUMBER,  ///< digits only, with a unit
    } kind{Kind::TEXT};
    float x{style::C}, y{style::C};  ///< the middle
    int size{24};                    ///< the closest one that there is a font for
    int width{0};                    ///< longer text ends in "...", 0 for no limit
    int height{0};                   ///< TEXT breaks into lines while there is room. 0 for a single line
    lv_color_t color{style::text()};
    std::string text, unit;
  };
  /// On a layer as large as the screen, which can be a card of CarouselSlide
  ContainerInfoCard(Canvas &canvas, lv_obj_t *parent, const std::vector<Item> &items);
  /// The same item with another text, unit or colour
  void set(size_t index, const Item &item);

 protected:
  const Font &font_(const Item &item) const;
  Canvas &canvas_;
  struct Labels {
    lv_obj_t *text, *unit;
  };
  std::vector<Labels> items_;
};

/// container-card: a round card over the screen below it, which is dimmed. For content that can only be read. The screen
/// below is not drawn again while the card is there, see Backdrop.
class ContainerCard {
 public:
  /// `parent` is a layer as large as the screen. `color` is Palette::option() of the hue of the content, so that the
  /// card stands out from the dimmed screen. A CarouselSlide in the card brings its own colours.
  ContainerCard(Canvas &canvas, lv_obj_t *parent, lv_color_t color = style::bg());
  /// As large as the screen. It is cut at the sides of the card, but not at its round edge.
  lv_obj_t *content() { return this->content_; }
  /// Is this px of the screen on the card? Outside of it, a tap closes the card.
  static bool is_inside(const Canvas &canvas, int x, int y);

 protected:
  std::unique_ptr<Backdrop> backdrop_;
  lv_obj_t *content_;
};

/// carousel-slide: goes from one card to the next one. The background takes longer than the content, so several lines
/// between two colours can be on their way when the cards change quickly.
class CarouselSlide {
 public:
  using Build = std::function<void(lv_obj_t *card)>;
  struct Card {
    Build build;
    lv_color_t color;
  };

  /// What slides
  enum class Kind : uint8_t {
    INFO,   ///< the info cards of Home. They are close to each other and fade on the way.
    CARD,   ///< the same in the content of a ContainerCard
    PANEL,  ///< whole screens, side by side
  };
  /// `parent` is a layer as large as the screen, or the content of a ContainerCard
  CarouselSlide(Canvas &canvas, lv_obj_t *parent, Kind kind);
  CarouselSlide(const CarouselSlide &) = delete;
  CarouselSlide &operator=(const CarouselSlide &) = delete;
  ~CarouselSlide() {
    lv_anim_delete(this, step);
    lv_anim_delete(this, background_step);
  }

  /// `build` puts the content on the new card. `direction`: 1 comes in as the next one, -1 as the previous one, 0 shows
  /// it at once. Another call starts from what is on the screen.
  void show(const Build &build, lv_color_t color, int direction);

  /// Follow a finger, see drag.h. `moved` is design px since grab(), to the right. `neighbour` gives the next card for 1
  /// and the previous one for -1, or nothing at the end. It is asked when that one comes into view.
  void grab();
  void drag(float moved, const std::function<std::optional<Card>(int step)> &neighbour);
  void release();

 protected:
  /// The left edge of a colour, which leans
  struct Line {
    float x, from;
    float drawn;  ///< on the screen
  };
  static void step(void *carousel, int32_t ms);
  static void background_step(void *carousel, int32_t ms);
  static void draw(lv_event_t *event);
  void start_();
  void place_();
  void place_lines_();
  size_t color_beside_(int side, lv_color_t color);
  void remove_old_();
  lv_obj_t *make_card_(const Build &build);
  lv_obj_t *part_(lv_obj_t *card, uint32_t index) const;

  Canvas &canvas_;
  Kind kind_;
  int step_;  ///< from one card to the next one
  lv_obj_t *background_, *cards_;
  lv_obj_t *card_{nullptr}, *old_card_{nullptr};
  int direction_{0};  ///< 1: the old card is at the left of the new one, -1: at the right
  float x_{0}, x_from_{0}, grab_{0};  ///< of the new card
  // From left to right. Line i is between the colours i and i + 1. All lines go away from the current colour.
  std::vector<lv_color_t> colors_;
  std::vector<Line> lines_;
  size_t current_{0};
  // The line that the finger moves, and where to. The others go on by themselves.
  int dragged_{-1};
  float dragged_x_{0};
};

}  // namespace esphome::knob_ui
