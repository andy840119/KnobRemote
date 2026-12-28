#include "container.h"

namespace esphome::knob_ui {

using style::C;

void ContainerOverlay::setup(lv_obj_t *screen) {
  this->root_ = this->canvas_.layer(screen);
  lv_obj_set_hidden(this->root_, true);
}

void ContainerOverlay::clear_() {
  lv_anim_delete(this, ring_shift_step);
  for (auto &part : this->parts_)
    part->stop();
  this->ring_parts_.clear();
  this->middle_ = this->ring_ = this->bottom_ = this->front_ = this->fill_ = nullptr;
  if (this->root_ != nullptr)
    lv_obj_clean(this->root_);
  this->parts_.clear();  // after the objects, because drawing them can use the parts
}

void ContainerOverlay::open(bool to_edge) {
  this->clear_();
  this->look_ = this->canvas_.overlay_look();
  for (lv_obj_t **layer : {&this->middle_, &this->ring_, &this->bottom_, &this->front_})
    *layer = this->canvas_.layer(this->root_);
  this->fill_ = this->canvas_.circle(this->middle_, C, C, to_edge ? C : this->look_.middle_r, style::bg());
  this->open_ = true;
}

void ContainerOverlay::set_tone(const Tone &tone) {
  if (this->fill_ == nullptr)
    return;
  const Palette palette(tone.hue);
  const MiddleColor option = this->canvas_.theme.middle;
  const bool by_value = option == MiddleColor::BY_VALUE;
  lv_color_t color = std::isnan(tone.temperature) ? palette.active : style::warm_cool(tone.temperature);
  if (tone.filled) {
    color = palette.active;
  } else if (option == MiddleColor::BLACK) {
    color = style::bg();
  } else {
    float share = by_value ? style::MIDDLE_LOW : style::MIDDLE_FIXED;
    if (by_value && !std::isnan(tone.temperature))
      share = style::MIDDLE_HIGH;
    if (by_value && !std::isnan(tone.brightness))
      share += (style::MIDDLE_HIGH - style::MIDDLE_LOW) * tone.brightness;
    color = style::tint(color, share);
  }
  lv_obj_set_style_bg_color(this->fill_, color, 0);
}

/// Puts the ring this far outside of its place
void ContainerOverlay::set_ring_shift_(float shift) {
  this->ring_shift_ = shift;
  for (const auto &part : this->ring_parts_) {
    const int diameter = this->canvas_.px(2 * (part.outer + shift));
    lv_obj_set_size(part.obj, diameter, diameter);
  }
  if (this->bottom_ != nullptr)
    lv_obj_align(this->bottom_, LV_ALIGN_CENTER, 0, this->canvas_.px(shift * 1.5f));
}

void ContainerOverlay::ring_shift_step(void *container, int32_t tenths) {
  static_cast<ContainerOverlay *>(container)->set_ring_shift_(tenths / 10.0f);
}

void ContainerOverlay::show() {
  lv_obj_set_hidden(this->root_, false);
  if (this->on_cover_)
    this->on_cover_(true);
  this->set_ring_shift_(0);
}

void ContainerOverlay::enter() {
  this->show();
  this->set_ring_shift_(style::ENTER_FROM);
  animate(this, ring_shift_step, style::ENTER_FROM * 10, 0, style::ENTER_MS, ease_out_path);
}

void ContainerOverlay::close() {
  if (!this->open_)
    return;
  this->open_ = false;
  if (this->on_cover_)
    this->on_cover_(false);
  for (auto &part : this->parts_)
    part->stop();
  lv_obj_delete(this->middle_);
  lv_obj_delete(this->front_);
  this->middle_ = this->front_ = this->fill_ = nullptr;
  animate(this, ring_shift_step, std::lround(this->ring_shift_ * 10), style::ENTER_FROM * 10, style::LEAVE_MS,
          ease_out_path, [](lv_anim_t *anim) {
            auto *container = static_cast<ContainerOverlay *>(anim->var);
            lv_obj_set_hidden(container->root_, true);
            container->clear_();
          });
}

OverlayPart ContainerOverlay::part_at(int x, int y) const {
  float dx, dy;
  this->canvas_.to_design(x, y, dx, dy);
  if (this->bottom_ != nullptr && lv_obj_get_child_count(this->bottom_) > 0 &&
      in_ring(dx, dy, style::BUTTON_ANGLE, style::BUTTON_DEG))
    return OverlayPart::BUTTON;
  return std::hypot(dx - C, dy - C) <= style::ARC_R - style::ARC_W ? OverlayPart::MIDDLE : OverlayPart::OUTSIDE;
}

}  // namespace esphome::knob_ui
