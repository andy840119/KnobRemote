#pragma once

#include <vector>

#include "canvas.h"

// Large areas that change with every picture of an animation. LVGL draws leaning edges, round edges and transparent
// areas through masks, which takes too long for that. These write whole rows into the picture instead.

namespace esphome::knob_ui {

/// Colours beside each other, with leaning lines between them
struct Bands {
  std::vector<lv_color_t> colors;  ///< from left to right
  std::vector<float> lines;        ///< design px. Line i is between the colours i and i + 1, here at half the height.
  float lean;                      ///< how far a line goes to the right for each px up
  float radius{0};                 ///< cut to a circle in the middle of the screen, or 0
};
/// For draw events. `screen` is where the design canvas is, in px. Covers what is below it.
void draw_bands(lv_layer_t *layer, const lv_area_t &screen, const Bands &bands);
/// `draw` is called instead of LVGL's own drawing of this object. `covers`: it fills the whole area, so LVGL does not
/// have to draw what is below.
void draw_instead(lv_obj_t *obj, lv_event_cb_t draw, void *user_data, bool covers);

/// Keeps a picture of everything below it on `parent`, a layer as large as the screen. While something above it moves,
/// what is below does not have to be drawn again. It does not see changes below, so use it for things that do not
/// change. Without enough memory, everything is drawn as usual.
class Backdrop {
 public:
  Backdrop(Canvas &canvas, lv_obj_t *parent);
  Backdrop(const Backdrop &) = delete;
  Backdrop &operator=(const Backdrop &) = delete;
  ~Backdrop();

 protected:
  static void draw(lv_event_t *event);
  static void check_cover(lv_event_t *event);
  void draw_(lv_layer_t *layer);

  lv_obj_t *obj_;
  uint16_t *picture_{nullptr};
  int size_;
  int rows_{0};  ///< that are already in the picture, from the top
};

}  // namespace esphome::knob_ui
