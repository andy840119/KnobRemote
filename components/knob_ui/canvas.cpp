#include "canvas.h"

#include <algorithm>
#include <iterator>

namespace esphome::knob_ui {

using style::C;

void Canvas::setup(int width, int height) {
  this->size_ = std::min(width, height);
  this->offset_x_ = (width - this->size_) / 2;
  this->offset_y_ = (height - this->size_) / 2;
}

int Canvas::px(float design) const { return std::lround(design * this->size_ / style::CANVAS); }

void Canvas::to_design(int x, int y, float &design_x, float &design_y) const {
  design_x = static_cast<float>(x - this->offset_x_) * style::CANVAS / this->size_;
  design_y = static_cast<float>(y - this->offset_y_) * style::CANVAS / this->size_;
}

const char *Canvas::glyph(const std::string &name) const {
  for (size_t i = 0; i < this->icon_count; i++) {
    if (name == this->icons[i].name)
      return this->icons[i].glyph;
  }
  return "";
}

static const Font &closest(const std::deque<Font> &fonts, int size) {
  const Font *best = &fonts.front();
  for (const auto &font : fonts) {
    if (std::abs(font.size - size) < std::abs(best->size - size))
      best = &font;
  }
  return *best;
}

const Font &Canvas::icon_font(int size) const { return closest(this->icon_fonts, this->px(size)); }
const Font &Canvas::number_font(int size) const { return closest(this->numbers, this->px(size)); }

float Canvas::text_width(const char *text, const Font &font) const {
  lv_point_t size;
  lv_text_get_size(&size, text, &font.font, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
  return static_cast<float>(size.x) * style::CANVAS / this->size_;
}

// ---------------- Building blocks ----------------

lv_obj_t *Canvas::layer(lv_obj_t *parent) {
  lv_obj_t *obj = lv_obj_create(parent);
  lv_obj_remove_style_all(obj);
  lv_obj_set_size(obj, this->size_, this->size_);
  lv_obj_center(obj);
  lv_obj_set_scrollable(obj, false);
  return obj;
}

void Canvas::set_font(lv_obj_t *label, const Font &font) { lv_obj_set_style_text_font(label, &font.font, 0); }

void Canvas::move_label(lv_obj_t *label, const Font &font, float x, float y) {
  // The design gives the visual middle of the text, so work from the baseline, not from the line height
  const float baseline = this->px(y) + (font.icon ? 0.375f : 0.355f) * font.size;
  const int top = std::lround(baseline) - (font.font.line_height - font.font.base_line);
  lv_obj_align(label, LV_ALIGN_TOP_MID, this->px(x - C), top);
}

void Canvas::set_text(lv_obj_t *label, const Font &font, const std::string &text, float x, float y) {
  if (text == lv_label_get_text(label))
    return;
  lv_label_set_text(label, text.c_str());
  this->move_label(label, font, x, y);
}

lv_obj_t *Canvas::label(lv_obj_t *parent, const Font &font, const char *text, lv_color_t color, float x, float y,
                        int max_width) {
  lv_obj_t *label = lv_label_create(parent);
  this->set_font(label, font);
  lv_obj_set_style_text_color(label, color, 0);
  lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
  if (max_width > 0) {
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_size(label, this->px(max_width), font.font.line_height);
  }
  lv_label_set_text(label, text);
  this->move_label(label, font, x, y);
  return label;
}

lv_obj_t *Canvas::icon(lv_obj_t *parent, int size, const char *glyph, lv_color_t color, float x, float y) {
  return this->label(parent, this->icon_font(size), glyph, color, x, y);
}

void Canvas::set_number(lv_obj_t *number_label, lv_obj_t *unit_label, const std::string &number,
                        const std::string &unit, float x, float y, bool large, int max_width) {
  const Font *font = large ? &this->number_xl : &this->number_l, *unit_font = &this->text_m;
  float number_width = this->text_width(number.c_str(), *font);
  float unit_width = this->text_width(unit.c_str(), *unit_font);
  if (number_width + unit_width > max_width) {
    font = &this->number_l;
    unit_font = &this->text_s;
    number_width = this->text_width(number.c_str(), *font);
    unit_width = this->text_width(unit.c_str(), *unit_font);
  }
  const float scale = static_cast<float>(style::CANVAS) / this->size_;
  const float gap = unit.empty() ? 0 : font->size * 0.06f * scale;
  const float left = x - (number_width + gap + unit_width) / 2;

  lv_label_set_text(number_label, number.c_str());
  this->set_font(number_label, *font);
  this->move_label(number_label, *font, left + number_width / 2, y);

  lv_label_set_text(unit_label, unit.c_str());
  this->set_font(unit_label, *unit_font);
  // On the baseline, but degrees sit at the top
  float dy = 0.355f * (font->size - unit_font->size) * scale;
  if (unit.rfind("°", 0) == 0)
    dy = -dy;
  this->move_label(unit_label, *unit_font, left + number_width + gap + unit_width / 2, y + dy);
}

lv_obj_t *Canvas::circle(lv_obj_t *parent, float x, float y, float radius, lv_color_t color) {
  lv_obj_t *obj = lv_obj_create(parent);
  lv_obj_remove_style_all(obj);
  const int diameter = this->px(radius * 2);
  lv_obj_set_size(obj, diameter, diameter);
  lv_obj_set_style_radius(obj, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_color(obj, color, 0);
  lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
  lv_obj_align(obj, LV_ALIGN_CENTER, this->px(x - C), this->px(y - C));
  return obj;
}

lv_obj_t *Canvas::circle_line(lv_obj_t *parent, float radius, float width, lv_color_t color) {
  lv_obj_t *obj = this->circle(parent, C, C, radius, color);
  lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(obj, this->px(width), 0);
  lv_obj_set_style_border_color(obj, color, 0);
  lv_obj_set_style_border_opa(obj, LV_OPA_COVER, 0);
  return obj;
}

lv_obj_t *Canvas::arc(lv_obj_t *parent, float start, float end, int outer, int width, lv_color_t color) {
  lv_obj_t *arc = lv_arc_create(parent);
  lv_obj_remove_style_all(arc);
  lv_obj_set_size(arc, this->px(outer * 2), this->px(outer * 2));
  lv_obj_center(arc);
  this->set_angles(arc, start, end);
  lv_arc_set_range(arc, 0, 1000);
  lv_arc_set_value(arc, 0);
  for (const lv_part_t part : {LV_PART_MAIN, LV_PART_INDICATOR}) {
    lv_obj_set_style_arc_width(arc, this->px(width), part);
    lv_obj_set_style_arc_rounded(arc, false, part);
  }
  lv_obj_set_style_arc_color(arc, color, LV_PART_MAIN);
  lv_obj_set_style_arc_opa(arc, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_arc_opa(arc, LV_OPA_TRANSP, LV_PART_INDICATOR);
  return arc;
}

/// Whole degrees from 0 to 359. Halves always go up, also below 0: two neighbours then meet at the same degree.
static int whole_degrees(float angle) { return (static_cast<int>(std::floor(angle + 0.5f)) + 720) % 360; }

void Canvas::set_angles(lv_obj_t *arc, float start, float end) {
  // LVGL works in whole degrees, and its 0 degrees is on the right
  lv_arc_set_bg_angles(arc, (whole_degrees(start) + 270) % 360, (whole_degrees(end) + 270) % 360);
}

void Canvas::set_arc_level(lv_obj_t *arc, float level, lv_color_t color) {
  lv_arc_set_value(arc, std::lround(level * 1000));
  lv_obj_set_style_arc_color(arc, color, LV_PART_INDICATOR);
  lv_obj_set_style_arc_opa(arc, level > 0 ? LV_OPA_COVER : LV_OPA_TRANSP, LV_PART_INDICATOR);
}

// A triangle at the line, and a rectangle for the rest
static void fill_from_line(lv_layer_t *layer, const lv_point_precise_t (&corners)[3], const lv_area_t &rest,
                           lv_color_t color) {
  lv_draw_triangle_dsc_t triangle;
  lv_draw_triangle_dsc_init(&triangle);
  triangle.color = color;
  triangle.opa = LV_OPA_COVER;
  std::copy(std::begin(corners), std::end(corners), triangle.p);
  lv_draw_triangle(layer, &triangle);
  if (rest.x1 > rest.x2 || rest.y1 > rest.y2)
    return;
  lv_draw_rect_dsc_t rect;
  lv_draw_rect_dsc_init(&rect);
  rect.bg_color = color;
  lv_draw_rect(layer, &rect, &rest);
}

void Canvas::draw_below(lv_layer_t *layer, const lv_area_t &area, float y, float lean, lv_color_t color) const {
  const int left = area.y1 + this->px(y + C * lean), right = area.y1 + this->px(y - C * lean);
  lv_area_t rest = area;
  rest.y1 = std::max<int32_t>(left, area.y1);
  fill_from_line(layer, {{area.x2 + 1, right}, {area.x2 + 1, left}, {area.x1, left}}, rest, color);
}

void Canvas::draw_right_of(lv_layer_t *layer, const lv_area_t &area, float x, float lean, int middle,
                           lv_color_t color) const {
  auto at = [&](int y) { return area.x1 + this->px(x) + static_cast<int>(std::lround((middle - y) * lean)); };
  const int top = at(area.y1), bottom = at(area.y2 + 1);
  lv_area_t rest = area;
  rest.x1 = std::max<int32_t>(top, area.x1);
  fill_from_line(layer, {{top, area.y1}, {top, area.y2 + 1}, {bottom, area.y2 + 1}}, rest, color);
}

lv_obj_t *Canvas::seam(lv_obj_t *parent, float angle, int outer, int width) {
  lv_obj_t *obj = this->circle(parent, C, C, outer, style::bg());
  lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
  const intptr_t degrees = whole_degrees(angle);
  lv_obj_set_user_data(obj, reinterpret_cast<void *>(degrees * 1000 + width));  // for draw_seam
  lv_obj_add_event_cb(obj, draw_seam, LV_EVENT_DRAW_MAIN, this);
  return obj;
}

void Canvas::draw_seam(lv_event_t *event) {
  auto *canvas = static_cast<Canvas *>(lv_event_get_user_data(event));
  auto *obj = static_cast<lv_obj_t *>(lv_event_get_target(event));
  const auto data = reinterpret_cast<intptr_t>(lv_obj_get_user_data(obj));
  lv_area_t area;
  lv_obj_get_coords(obj, &area);
  const float x = (area.x1 + area.x2) / 2.0f, y = (area.y1 + area.y2) / 2.0f;
  const float outer = lv_area_get_width(&area) / 2.0f + 1, inner = outer - canvas->px(data % 1000) - 1;
  const float angle = data / 1000 * DEG;
  auto point = [&](float radius) {
    lv_point_precise_t p;
    p.x = std::lround(x + radius * std::sin(angle));
    p.y = std::lround(y - radius * std::cos(angle));
    return p;
  };
  lv_draw_line_dsc_t line;
  lv_draw_line_dsc_init(&line);
  line.color = style::bg();
  line.width = canvas->px(style::SEAM_W);
  line.p1 = point(outer);
  line.p2 = point(inner);
  lv_draw_line(lv_event_get_layer(event), &line);
}

bool in_ring(float x, float y, float angle, float width) {
  if (std::hypot(x - C, y - C) <= look_of(Lines::THICK).center_r)
    return false;
  const float touched = std::atan2(x - C, C - y) / DEG;
  const float distance = std::fabs(std::fmod(touched - angle + 900.0f, 360.0f) - 180.0f);
  return distance <= width / 2;
}

// ---------------- Animations ----------------

float ease_out(float t) { return 1 - std::pow(1 - std::clamp(t, 0.0f, 1.0f), 3.0f); }

int32_t ease_out_path(const lv_anim_t *anim) {
  const float t = ease_out(static_cast<float>(anim->act_time) / anim->duration);
  return anim->start_value + std::lround((anim->end_value - anim->start_value) * t);
}

void animate(void *var, lv_anim_exec_xcb_t step, int from, int to, uint32_t ms, lv_anim_path_cb_t path,
             lv_anim_completed_cb_t completed) {
  lv_anim_t anim;
  lv_anim_init(&anim);
  lv_anim_set_var(&anim, var);
  lv_anim_set_exec_cb(&anim, step);
  lv_anim_set_values(&anim, from, to);
  lv_anim_set_duration(&anim, ms);
  lv_anim_set_path_cb(&anim, path);
  lv_anim_set_completed_cb(&anim, completed);
  lv_anim_start(&anim);
}

void animate_forever(void *var, lv_anim_exec_xcb_t step, int values, uint32_t ms) {
  lv_anim_t anim;
  lv_anim_init(&anim);
  lv_anim_set_var(&anim, var);
  lv_anim_set_exec_cb(&anim, step);
  lv_anim_set_values(&anim, 0, values);
  lv_anim_set_duration(&anim, ms);
  lv_anim_set_repeat_count(&anim, LV_ANIM_REPEAT_INFINITE);
  lv_anim_start(&anim);
}

static void limit_step(void *arc, int32_t lit) {
  auto *obj = static_cast<lv_obj_t *>(arc);
  lv_obj_set_style_arc_color(obj, lit ? Palette(style::HUE_DANGER).active
                                      : lv_obj_get_style_arc_color(obj, LV_PART_INDICATOR), LV_PART_MAIN);
}

// LVGL ends the animation together with the arc
void flash_limit(lv_obj_t *arc, lv_color_t color) {
  // The indicator of these arcs is not shown, so its colour can keep the one to go back to
  lv_obj_set_style_arc_color(arc, color, LV_PART_INDICATOR);
  animate(arc, limit_step, 1, 0, style::LIMIT_FLASH_MS, lv_anim_path_step);
}
void stop_flash_limit(lv_obj_t *arc) { lv_anim_delete(arc, limit_step); }

}  // namespace esphome::knob_ui
