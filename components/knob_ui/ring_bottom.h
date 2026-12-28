#pragma once

#include <string>

#include "container.h"

namespace esphome::knob_ui {

/// ring-bottom-button: the one button at the bottom. It has a text or an icon.
class RingBottomButton final : public Part {
 public:
  struct Value {
    std::string text;
    std::string icon;  ///< the character itself, see Canvas::glyph()
    int icon_size{48};
    int icon_y{146};            ///< from the middle of the screen
    int filled_hue{NOT_FILLED};  ///< the vivid colour of this hue, for the most important action
    bool dark{false};           ///< on a panel
  };
  static constexpr int NOT_FILLED = -2;

  explicit RingBottomButton(ContainerOverlay &container)
      : RingBottomButton(container.canvas(), container.bottom(), container.look()) {}
  /// On any layer, for example on a panel
  RingBottomButton(Canvas &canvas, lv_obj_t *parent, const Look &look);
  void set(const Value &value);

 protected:
  Canvas &canvas_;
  lv_obj_t *arc_, *label_;
};

}  // namespace esphome::knob_ui
