#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "canvas.h"

// A panel with its controls. Each part is described in design/device/ui-library/panel/, in the folder of its name.

namespace esphome::knob_ui {

/// What a panel shows for one control
struct PanelItem {
  // Where it is. Fixed after the panel is made.
  bool center{false};
  float angle{0}, width{60};  ///< on the ring: its middle, and how wide it is
  int hue{HUE_NONE};
  bool focused{false};   ///< white outline: the current one in Knob UX
  bool disabled{false};  ///< faded
  bool read_only{false};  ///< grey, only the icon has the hue

  // What it shows
  std::string icon;            ///< the character itself, see Canvas::glyph()
  std::string text;            ///< one line. On the ring only when there is room.
  std::string second;          ///< a second line of text. Then there is no icon on the ring.
  std::optional<lv_color_t> color;  ///< a colour that is shown as it is: a dot, or the whole centre
  std::string number, unit;    ///< in the centre, instead of the text
  bool on{false};              ///< filled with the vivid colour
  bool plus_minus{false};      ///< the small sign for a control that only knows up and down
  float level{NAN};            ///< 0 to 1: filled this far
};

/// One control on a panel
class PanelPart {
 public:
  virtual ~PanelPart() = default;
  /// Only what it shows
  virtual void set(const PanelItem &item) = 0;
};

/// panel-segment: a part of the outer ring
class PanelSegment final : public PanelPart {
 public:
  /// `background`: when it is off. `below_start` and `below_end`: degrees that go on below a neighbour, so that nothing
  /// shows between them.
  PanelSegment(Canvas &canvas, lv_obj_t *parent, const PanelItem &item, lv_color_t background, int below_start,
               int below_end);
  void set(const PanelItem &item) override;

 protected:
  Canvas &canvas_;
  Palette palette_;
  lv_color_t background_;
  float angle_, width_, x_, y_;
  lv_obj_t *fill_, *level_, *icon_, *text_, *second_, *sign_, *dot_, *dot_edge_;
};

/// panel-center: the control in the middle
class PanelCenter final : public PanelPart {
 public:
  PanelCenter(Canvas &canvas, lv_obj_t *parent, const PanelItem &item);
  void set(const PanelItem &item) override;

 protected:
  Canvas &canvas_;
  Palette palette_;
  int radius_;
  lv_obj_t *fill_, *level_, *icon_, *text_, *second_, *unit_{nullptr}, *sign_;
};

/// panel-layout: all controls of a panel, and which one is at a point. The button at the bottom and its ticks are
/// RingBottomButton and RingPage on the same layer or on one above it, because they stay when a panel slides.
class PanelLayout {
 public:
  static constexpr int NOTHING = -1, BUTTON = -2;

  PanelLayout(Canvas &canvas, lv_obj_t *parent, const std::vector<PanelItem> &items);
  void set(size_t index, const PanelItem &item) { this->parts_[index]->set(item); }
  /// The index of the control at this px of the screen, or one of the above
  static int item_at(const Canvas &canvas, const std::vector<PanelItem> &items, int x, int y);

 protected:
  std::vector<std::unique_ptr<PanelPart>> parts_;
};

}  // namespace esphome::knob_ui
