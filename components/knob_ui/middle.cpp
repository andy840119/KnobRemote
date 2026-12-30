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

// ---------------- Reading ----------------

/// Heights of the lines, the size of the icon and the font of a value in words. As MiddleReading::Kind.
struct ReadingLines {
  int title, value, detail, icon;
  int text;  ///< without a value
};
static constexpr ReadingLines READING_LINES[] = {{82, 162, 236, 36, C}, {116, 200, 236, 36, 196}, {96, 168, 236, 48, C}};
static constexpr int READING_FOOTER_Y = 272;
static constexpr int READING_SIDE_X = 60;  ///< from the centre

MiddleReading::MiddleReading(Canvas &canvas, lv_obj_t *parent, Kind kind) : canvas_(canvas), kind_(kind) {
  const ReadingLines &lines = READING_LINES[static_cast<int>(kind)];
  auto add = [&](const Font &font, lv_color_t color, float x, float y, int width = 0) {
    return canvas.label(parent, font, "", color, x, y, width);
  };
  const bool on_card = kind != Kind::SCREEN;
  this->icon_ = canvas.icon(parent, lines.icon, "", style::text(), C, lines.title);
  this->title_ = add(canvas.text_s, on_card ? style::text() : style::muted(), C, lines.title);
  this->value_ = add(canvas.number_xl, style::text(), C, lines.value);
  this->unit_ = add(canvas.text_m, style::text(), C, lines.value);
  this->left_ = add(canvas.text_s, style::text(), C - READING_SIDE_X, lines.detail);
  this->right_ = add(canvas.text_s, style::text(), C + READING_SIDE_X, lines.detail);
  this->text_ = add(kind == Kind::CARD ? canvas.text_m : canvas.text_s,
                    kind == Kind::DAY ? style::muted() : style::text(), C, C);
  this->footer_ = add(canvas.text_s, style::muted(), C, READING_FOOTER_Y, 212);
  lv_label_set_long_mode(this->footer_, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
}

void MiddleReading::set(const Value &value) {
  const ReadingLines &lines = READING_LINES[static_cast<int>(this->kind_)];
  const Font &small = this->canvas_.text_s;
  if (value.title != this->shown_.title || value.icon != this->shown_.icon) {
    // Centred together
    const float width = this->canvas_.text_width(value.title.c_str(), small);
    const float left = value.icon.empty() ? 0 : lines.icon + 10;
    lv_label_set_text(this->title_, value.title.c_str());
    this->canvas_.move_label(this->title_, small, C + left / 2, lines.title);
    lv_label_set_text(this->icon_, value.icon.c_str());
    this->canvas_.move_label(this->icon_, this->canvas_.icon_font(lines.icon), C - (width + 10) / 2, lines.title);
  }
  if (!value.icon.empty())
    lv_obj_set_style_text_color(this->icon_, Palette(value.hue).line, 0);
  if (value.value != this->shown_.value || value.unit != this->shown_.unit)
    this->canvas_.set_number(this->value_, this->unit_, value.value, value.unit, C, lines.value, true, 240);
  this->canvas_.set_text(this->left_, small, value.left, C - READING_SIDE_X, lines.detail);
  this->canvas_.set_text(this->right_, small, value.right, C + READING_SIDE_X, lines.detail);
  this->canvas_.set_text(this->footer_, small, value.footer, C, READING_FOOTER_Y);
  if (value.text != this->shown_.text || value.value.empty() != this->shown_.value.empty()) {
    lv_label_set_text(this->text_, value.text.c_str());
    this->canvas_.move_label(this->text_, this->kind_ == Kind::CARD ? this->canvas_.text_m : small, C,
                             value.value.empty() ? lines.text : lines.detail);
  }
  this->shown_ = value;
}

// ---------------- Color ----------------

MiddleColor::MiddleColor(ContainerOverlay &container) {
  Canvas &canvas = container.canvas();
  this->title_ = canvas.label(container.middle(), canvas.text_s, "", style::text(), C, 56, 190);
  this->circle_ = canvas.circle(container.middle(), C, C, style::COLOR_R, style::bg());
}

void MiddleColor::set(const std::string &title, lv_color_t color) {
  lv_label_set_text(this->title_, title.c_str());
  lv_obj_set_style_bg_color(this->circle_, color, 0);
}

// ---------------- Icon ----------------

MiddleIcon::MiddleIcon(ContainerOverlay &container, int hue, Kind kind) : palette_(hue) {
  Canvas &canvas = container.canvas();
  lv_obj_t *parent = container.middle();
  auto add = [&](int size, float icon_y, float text_y, int width) {
    this->icon_ = canvas.icon(parent, size, "", this->palette_.line, C, icon_y);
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
                              value.filled ? this->palette_.ink
                              : value.off  ? this->palette_.track
                                           : this->palette_.line,
                              0);
  lv_label_set_text(this->text_, value.text.c_str());
  lv_obj_set_style_text_color(this->text_, value.filled ? this->palette_.ink : style::text(), 0);
  if (this->title_ != nullptr) {
    lv_label_set_text(this->title_, value.title.c_str());
    lv_obj_set_style_text_color(this->title_, value.filled ? this->palette_.ink : style::muted(), 0);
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
      lv_obj_set_style_text_color(self->sides_[side], lit == side + 1 ? self->palette_.line : style::muted(), 0);
  }
}

// ---------------- Status and check ----------------

MiddleStatus::MiddleStatus(Canvas &canvas, lv_obj_t *parent, int radius) {
  canvas.circle(parent, C, C, radius + style::SEAM_W, style::bg());
  this->circle_ = canvas.circle(parent, C, C, radius, style::bg());
  this->icon_ = canvas.icon(parent, 72, "", style::black(), C, 146);
  this->text_ = canvas.label(parent, canvas.text_m, "", style::black(), C, 216, 200);
}

void MiddleStatus::set(const Value &value) {
  lv_obj_set_style_bg_color(this->circle_, Palette(value.hue).active, 0);
  for (lv_obj_t *obj : {this->icon_, this->text_})
    lv_obj_set_style_text_color(obj, Palette(value.hue).ink, 0);
  lv_label_set_text(this->icon_, value.icon.c_str());
  lv_label_set_text(this->text_, value.text.c_str());
}

static constexpr int CHECK_EDGE = 5;

MiddleCheck::MiddleCheck(ContainerOverlay &container, bool outlined) {
  Canvas &canvas = container.canvas();
  this->layer_ = canvas.layer(container.front());
  auto add = [&](lv_color_t color, float x, float y) {
    canvas.icon(this->layer_, 60, canvas.glyph("check-bold"), color, style::CHECK_X + x, style::CHECK_Y + y);
  };
  // LVGL has no edge for text, so the black one is drawn around it
  for (int side = 0; outlined && side < 8; side++)
    add(style::bg(), CHECK_EDGE * std::sin(side * 45 * DEG), CHECK_EDGE * std::cos(side * 45 * DEG));
  add(style::text(), 0, 0);
  this->set(false);
}

void MiddleCheck::set(bool shown) { lv_obj_set_hidden(this->layer_, !shown); }

}  // namespace esphome::knob_ui
