#pragma once

#include <lvgl.h>

#include <deque>
#include <string>

#include "theme.h"

#include "esphome/components/font/font.h"

namespace esphome::knob_ui {

struct Icon {
  const char *name;
  const char *glyph;  ///< UTF-8
};

/// A font with the size it was made for
struct Font {
  lv_font_t font{};
  int size{0};
  bool icon{false};

  /// `second` is used for the characters that `first` does not have
  void set(const esphome::font::Font *first, int font_size, const esphome::font::Font *second = nullptr) {
    this->font = *first->get_lv_font();
    if (second != nullptr)
      this->font.fallback = second->get_lv_font();
    this->size = font_size;
  }
};

/// The screen, its fonts and icons, and the building blocks that every part is made of. All sizes and places are given
/// on the design canvas, see theme.h.
class Canvas {
 public:
  Font text_s, text_m;          // 24 and 40, with Chinese
  Font number_l, number_xl;     // 64 and 96, digits only
  std::deque<Font> numbers;     // digits in the sizes in between
  std::deque<Font> icon_fonts;  // LVGL keeps pointers to these
  const Icon *icons{nullptr};
  size_t icon_count{0};

  Theme theme;
  const Look &overlay_look() const { return look_of(this->theme.overlay_lines); }
  const Look &panel_look() const { return look_of(this->theme.panel_lines); }

  void setup(int width, int height);

  int size() const { return this->size_; }  ///< px of the real screen
  int px(float design) const;               ///< from the design canvas to this screen
  void to_design(int x, int y, float &design_x, float &design_y) const;
  const char *glyph(const std::string &name) const;  ///< empty for an unknown name
  const Font &icon_font(int size) const;             ///< the one with the closest size
  const Font &number_font(int size) const;           ///< the same for digits
  float text_width(const char *text, const Font &font) const;  ///< in design px

  /// A layer as large as the screen
  lv_obj_t *layer(lv_obj_t *parent);
  /// x and y are the middle of the text. With max_width, longer text ends in "...".
  lv_obj_t *label(lv_obj_t *parent, const Font &font, const char *text, lv_color_t color, float x, float y,
                  int max_width = 0);
  lv_obj_t *icon(lv_obj_t *parent, int size, const char *glyph, lv_color_t color, float x, float y);
  /// Does nothing when it is the same, so that it is not drawn again
  void set_text(lv_obj_t *label, const Font &font, const std::string &text, float x, float y);
  void move_label(lv_obj_t *label, const Font &font, float x, float y);
  void set_font(lv_obj_t *label, const Font &font);
  /// A number and its unit, centred together. Smaller when it is wider than max_width.
  void set_number(lv_obj_t *number_label, lv_obj_t *unit_label, const std::string &number, const std::string &unit,
                  float x, float y, bool large, int max_width);
  lv_obj_t *circle(lv_obj_t *parent, float x, float y, float radius, lv_color_t color);
  lv_obj_t *circle_line(lv_obj_t *parent, float radius, float width, lv_color_t color);
  lv_obj_t *arc(lv_obj_t *parent, float start, float end, int outer, int width, lv_color_t color);
  void set_angles(lv_obj_t *arc, float start, float end);
  /// Fills this part of an arc, from its start
  void set_arc_level(lv_obj_t *arc, float level, lv_color_t color);
  // For draw events: fill an area from a leaning line on. The area is as wide as the screen.
  /// The line crosses the middle of the area at `y`, and is higher on the right
  void draw_below(lv_layer_t *layer, const lv_area_t &area, float y, float lean, lv_color_t color) const;
  /// The line is at `x` where the height is `middle` in px of the screen, and further to the right above it
  void draw_right_of(lv_layer_t *layer, const lv_area_t &area, float x, float lean, int middle, lv_color_t color) const;
  /// A thin black line across a ring
  lv_obj_t *seam(lv_obj_t *parent, float angle, int outer, int width);

 protected:
  static void draw_seam(lv_event_t *event);

  int size_{360};
  int offset_x_{0}, offset_y_{0};
};

static constexpr float DEG = static_cast<float>(M_PI) / 180.0f;
inline float polar_x(float angle, float radius) { return style::C + radius * std::sin(angle * DEG); }
inline float polar_y(float angle, float radius) { return style::C - radius * std::cos(angle * DEG); }
/// Is this point of the canvas on a part of the outer ring, for touching it?
bool in_ring(float x, float y, float angle, float width);

float ease_out(float t);
int32_t ease_out_path(const lv_anim_t *anim);
/// Replaces a running animation with the same var and step
void animate(void *var, lv_anim_exec_xcb_t step, int from, int to, uint32_t ms,
             lv_anim_path_cb_t path = lv_anim_path_linear, lv_anim_completed_cb_t completed = nullptr);
/// Starts again after `ms`, until it is deleted. Counts from 0 to `values`.
void animate_forever(void *var, lv_anim_exec_xcb_t step, int values, uint32_t ms);
/// Turned past the end: this arc turns red for a moment, and then `color` again
void flash_limit(lv_obj_t *arc, lv_color_t color = style::text());
void stop_flash_limit(lv_obj_t *arc);

}  // namespace esphome::knob_ui
