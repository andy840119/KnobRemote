#include "middle.h"

namespace esphome::knob_ui {

using style::C;

// ---------------- Value ----------------

static constexpr int VALUE_Y = 170;

MiddleValue::MiddleValue(ContainerOverlay &container) : canvas_(container.canvas()) {
  this->title_ = this->canvas_.label(container.middle(), this->canvas_.text_s, "", style::text(), C, 84, 190);
  this->value_ = this->canvas_.label(container.middle(), this->canvas_.number_xl, "", style::text(), C, VALUE_Y);
  this->unit_ = this->canvas_.label(container.middle(), this->canvas_.text_m, "", style::text(), C, VALUE_Y);
}

void MiddleValue::set(const Value &value) {
  lv_label_set_text(this->title_, value.title.c_str());
  this->canvas_.set_number(this->value_, this->unit_, value.value, value.unit, C, VALUE_Y, true, 250);
}

// ---------------- Icon ----------------

MiddleIcon::MiddleIcon(ContainerOverlay &container, int hue, Kind kind) : palette_(hue) {
  Canvas &canvas = container.canvas();
  lv_obj_t *parent = container.middle();
  auto add = [&](int size, float icon_y, float text_y, int width) {
    this->icon_ = canvas.icon(parent, size, "", this->palette_.active, C, icon_y);
    this->text_ = canvas.label(parent, canvas.text_m, "", style::text(), C, text_y, width);
  };
  switch (kind) {
    case Kind::BUTTON:
      add(96, 128, 208, 270);
      this->hint_ = canvas.label(parent, canvas.text_s, "", style::muted(), C, 264);
      break;
    case Kind::SWITCH:
      this->title_ = canvas.label(parent, canvas.text_s, "", style::muted(), C, 66, 210);
      add(120, 160, 264, 270);
      break;
    case Kind::PLUS_MINUS:
      add(80, 140, 214, 210);
      for (int plus = 0; plus < 2; plus++) {
        this->sides_[plus] = canvas.icon(parent, 56, canvas.glyph(plus ? "plus" : "minus"), style::muted(),
                                         C + (plus ? style::SIDE_X : -style::SIDE_X), C);
      }
      break;
  }
}

void MiddleIcon::stop() { lv_anim_delete(this, step); }

void MiddleIcon::set(const Value &value) {
  lv_label_set_text(this->icon_, value.icon.c_str());
  lv_obj_set_style_text_color(this->icon_,
                              value.filled ? style::on_active()
                              : value.off  ? this->palette_.track
                                           : this->palette_.active,
                              0);
  lv_label_set_text(this->text_, value.text.c_str());
  lv_obj_set_style_text_color(this->text_, value.filled ? style::on_active() : style::text(), 0);
  if (this->title_ != nullptr) {
    lv_label_set_text(this->title_, value.title.c_str());
    lv_obj_set_style_text_color(this->title_, value.filled ? style::on_active() : style::muted(), 0);
  }
  if (this->hint_ != nullptr)
    lv_label_set_text(this->hint_, value.hint.c_str());
}

void MiddleIcon::flash(bool plus) { animate(this, step, plus ? 2 : 1, 0, style::SIDE_FLASH_MS, lv_anim_path_step); }

/// lit: 1 for −, 2 for +, 0 for none
void MiddleIcon::step(void *middle, int32_t lit) {
  auto *self = static_cast<MiddleIcon *>(middle);
  for (int side = 0; side < 2; side++) {
    if (self->sides_[side] != nullptr)
      lv_obj_set_style_text_color(self->sides_[side], lit == side + 1 ? self->palette_.active : style::muted(), 0);
  }
}

// ---------------- Status and check ----------------

MiddleStatus::MiddleStatus(Canvas &canvas, lv_obj_t *parent, int radius, int line) {
  canvas.circle(parent, C, C, radius + line, style::bg());
  this->circle_ = canvas.circle(parent, C, C, radius, style::bg());
  this->icon_ = canvas.icon(parent, 72, "", style::on_active(), C, 146);
  this->text_ = canvas.label(parent, canvas.text_m, "", style::on_active(), C, 216);
}

void MiddleStatus::set(const Value &value) {
  lv_obj_set_style_bg_color(this->circle_, Palette(value.hue).active, 0);
  lv_label_set_text(this->icon_, value.icon.c_str());
  lv_label_set_text(this->text_, value.text.c_str());
}

MiddleCheck::MiddleCheck(ContainerOverlay &container)
    : icon_(container.canvas().icon(container.front(), 60, container.canvas().glyph("check-bold"), style::text(),
                                    style::CHECK_X, style::CHECK_Y)) {
  this->set(false);
}

void MiddleCheck::set(bool shown) { lv_obj_set_hidden(this->icon_, !shown); }

}  // namespace esphome::knob_ui
