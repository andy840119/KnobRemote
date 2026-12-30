#include "middle_fields.h"

namespace esphome::knob_ui {

using style::C;

static constexpr int ARROW_W = 30, ARROW_H = 15;
static constexpr float TOUCH_MARGIN = 14;  ///< around a number, because it is small

MiddleFields::MiddleFields(ContainerOverlay &container, int hue)
    : canvas_(container.canvas()), palette_(hue), parent_(container.middle()) {
  this->title_ = this->canvas_.label(this->parent_, this->canvas_.text_s, "", style::text(), C, 84, 190);
  this->selected_ = this->canvas_.circle(this->parent_, C, C, 1, this->palette_.active);
  lv_obj_set_style_radius(this->selected_, 0, 0);
  for (int down = 0; down < 2; down++) {
    lv_obj_t *arrow = this->canvas_.circle(this->parent_, C, C, 1, style::bg());
    lv_obj_set_style_bg_opa(arrow, LV_OPA_TRANSP, 0);
    lv_obj_set_size(arrow, this->canvas_.px(ARROW_W), this->canvas_.px(ARROW_H));
    lv_obj_set_user_data(arrow, reinterpret_cast<void *>(static_cast<intptr_t>(down)));
    lv_obj_add_event_cb(arrow, draw_arrow, LV_EVENT_DRAW_MAIN, nullptr);
    this->arrows_[down] = arrow;
  }
  this->show_arrows_(BOTH);
  animate_forever(this, blink_step, 2, 2 * style::ARROW_BLINK_MS);
}

void MiddleFields::stop() {
  lv_anim_delete(this, blink_step);
  lv_anim_delete(this, turned_step);
}

void MiddleFields::set(const std::string &title, const std::vector<Row> &rows, int selected, bool lit) {
  lv_label_set_text(this->title_, title.c_str());
  lv_obj_set_style_text_color(this->title_, lit ? this->palette_.line : style::text(), 0);
  this->canvas_.move_label(this->title_, this->canvas_.text_s, C, rows.size() > 1 ? 66 : 84);
  if (const bool selecting = selected != NOTHING; selecting != this->selecting_) {
    this->selecting_ = selecting;
    this->stop();
    lv_obj_set_hidden(this->selected_, !selecting);
    this->show_arrows_(selecting ? BOTH : HIDDEN);
    if (selecting)
      animate_forever(this, blink_step, 2, 2 * style::ARROW_BLINK_MS);
  }
  size_t index = 0;
  for (const Row &row : rows) {
    const Font &font = row.size == 96   ? this->canvas_.number_xl
                       : row.size == 64 ? this->canvas_.number_l
                                        : this->canvas_.number_font(row.size);
    auto is_number = [](const std::string &part) { return part != "/" && part != ":"; };
    auto width = [&](const std::string &part) {
      return this->canvas_.text_width(part.c_str(), font) + 2 * row.size * row.space * (is_number(part) ? 0.13f : 0.08f);
    };
    float x = 0;
    for (const auto &part : row.parts)
      x += width(part);
    x = C - x / 2;
    for (const auto &part : row.parts) {
      if (index == this->fields_.size())
        this->fields_.push_back({.label = this->canvas_.label(this->parent_, font, "", style::text(), C, C)});
      Field &field = this->fields_[index];
      const bool here = static_cast<int>(index++) == selected;
      field.width = width(part);
      field.height = row.size * 1.12f;
      field.x = x + field.width / 2;
      field.y = row.y;
      field.number = is_number(part);
      x += field.width;
      this->canvas_.set_font(field.label, font);
      lv_label_set_text(field.label, part.c_str());
      this->canvas_.move_label(field.label, font, field.x, field.y);
      lv_obj_set_style_text_color(field.label,
                                  here ? this->palette_.ink : field.number ? style::text() : style::muted(), 0);
      if (!here)
        continue;
      auto place = [&](lv_obj_t *obj, float y) {
        lv_obj_align(obj, LV_ALIGN_CENTER, this->canvas_.px(field.x - C), this->canvas_.px(y - C));
      };
      lv_obj_set_size(this->selected_, this->canvas_.px(field.width), this->canvas_.px(field.height));
      place(this->selected_, field.y);
      place(this->arrows_[0], field.y - field.height / 2 - 16);
      place(this->arrows_[1], field.y + field.height / 2 + 16);
    }
  }
  for (; this->fields_.size() > index; this->fields_.pop_back())
    lv_obj_delete(this->fields_.back().label);
}

void MiddleFields::show_arrows_(Arrows arrows) {
  for (int down = 0; down < 2; down++) {
    lv_obj_set_hidden(this->arrows_[down], arrows != BOTH && arrows != (down ? DOWN : UP));
    lv_obj_set_style_text_color(this->arrows_[down], arrows == BOTH ? this->palette_.line : style::text(), 0);
  }
}

void MiddleFields::blink_step(void *fields, int32_t half) {
  static_cast<MiddleFields *>(fields)->show_arrows_(half == 0 ? BOTH : HIDDEN);
}

void MiddleFields::turned(bool up) {
  if (!this->selecting_)
    return;
  this->turned_up_ = up;
  lv_anim_delete(this, blink_step);
  animate(this, turned_step, 1, 0, style::ARROW_TURNED_MS, lv_anim_path_step, [](lv_anim_t *anim) {
    animate_forever(anim->var, blink_step, 2, 2 * style::ARROW_BLINK_MS);
  });
}

void MiddleFields::turned_step(void *fields, int32_t left) {
  auto *self = static_cast<MiddleFields *>(fields);
  self->show_arrows_(left == 0 ? BOTH : self->turned_up_ ? UP : DOWN);
}

void MiddleFields::draw_arrow(lv_event_t *event) {
  auto *obj = static_cast<lv_obj_t *>(lv_event_get_target(event));
  const bool down = lv_obj_get_user_data(obj) != nullptr;
  lv_area_t area;
  lv_obj_get_coords(obj, &area);
  lv_draw_triangle_dsc_t triangle;
  lv_draw_triangle_dsc_init(&triangle);
  triangle.color = lv_obj_get_style_text_color(obj, LV_PART_MAIN);
  triangle.opa = LV_OPA_COVER;
  const int base = down ? area.y1 : area.y2, tip = down ? area.y2 : area.y1;
  triangle.p[0] = {area.x1, base};
  triangle.p[1] = {area.x2, base};
  triangle.p[2] = {(area.x1 + area.x2) / 2, tip};
  lv_draw_triangle(lv_event_get_layer(event), &triangle);
}

int MiddleFields::field_at(int x, int y) const {
  float dx, dy;
  this->canvas_.to_design(x, y, dx, dy);
  int nearest = NOTHING;
  float distance = 1000;
  for (size_t i = 0; i < this->fields_.size(); i++) {
    const Field &field = this->fields_[i];
    const float away = std::fabs(dx - field.x);
    if (!field.number || std::fabs(dy - field.y) > field.height / 2 + TOUCH_MARGIN ||
        away > field.width / 2 + TOUCH_MARGIN || away >= distance)
      continue;
    nearest = i;
    distance = away;
  }
  return nearest;
}

}  // namespace esphome::knob_ui
