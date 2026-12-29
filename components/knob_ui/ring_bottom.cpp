#include "ring_bottom.h"

namespace esphome::knob_ui {

using style::C;

RingBottomButton::RingBottomButton(Canvas &canvas, lv_obj_t *parent, const Look &look) : canvas_(canvas) {
  const float middle = style::BUTTON_ANGLE, half = style::BUTTON_DEG / 2.0f;
  auto arc = [&](float half_angle, int width, lv_color_t color) {
    return canvas.arc(parent, middle - half_angle, middle + half_angle, look.ring_r, width, color);
  };
  if (look.lines == Lines::NONE) {
    // One degree over the ring, so that nothing shows between them
    this->arc_ = arc(half + 1, look.ring_w, style::raised());
  } else if (look.lines == Lines::THIN) {
    arc(half, look.ring_w + style::SEAM_W, style::bg());
    this->arc_ = arc(half, look.ring_w, style::raised());
    for (const float side : {-half, half})
      canvas.seam(parent, middle + side, look.ring_r, look.ring_w);
  } else {
    arc(half + 1, look.ring_w + 4, style::bg());
    this->arc_ = arc(half - 1, look.ring_w, style::raised());
  }
  this->label_ = canvas.label(parent, canvas.text_s, "", style::text(), C, C + 146);
}

void RingBottomButton::set(const Value &value) {
  const bool filled = value.filled_hue != NOT_FILLED, icon = !value.icon.empty();
  lv_obj_set_style_arc_color(this->arc_,
                             filled       ? Palette(value.filled_hue).active
                             : value.dark ? style::surface()
                                          : style::raised(),
                             LV_PART_MAIN);
  const Font &font = icon ? this->canvas_.icon_font(value.icon_size) : this->canvas_.text_s;
  this->canvas_.set_font(this->label_, font);
  lv_obj_set_style_text_color(this->label_, filled ? Palette(value.filled_hue).ink : style::text(), 0);
  lv_label_set_text(this->label_, icon ? value.icon.c_str() : value.text.c_str());
  this->canvas_.move_label(this->label_, font, C, C + (icon ? value.icon_y : 146));
}

}  // namespace esphome::knob_ui
