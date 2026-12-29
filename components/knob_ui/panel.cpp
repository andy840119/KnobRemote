#include "panel.h"

#include <algorithm>

namespace esphome::knob_ui {

using style::C;

static constexpr int DOT_R = 9;  ///< of a colour on the ring

// ---------------- Segment ----------------

PanelSegment::PanelSegment(Canvas &canvas, lv_obj_t *parent, const PanelItem &item, lv_color_t background,
                           int below_start, int below_end)
    : canvas_(canvas), palette_(item.hue), background_(background), angle_(item.angle), width_(item.width) {
  const Look &look = canvas.panel_look();
  const float radius = look.ring_r - look.ring_w / 2.0f;
  const float gap = look.lines == Lines::THICK ? style::GAP_DEG / 2.0f : 0;
  const float half = std::fmax(item.width / 2 - gap, 2.0f);
  float start = item.angle - half - below_start, end = item.angle + half + below_end;
  int inset = 0;
  if (item.focused) {
    // A white part with a smaller one on top makes the outline
    canvas.arc(parent, start, end, look.ring_r, look.ring_w, style::text());
    inset = style::FOCUS_W;
    start += inset / radius / DEG;
    end -= inset / radius / DEG;
  }
  auto part = [&]() {
    return canvas.arc(parent, start, end, look.ring_r - inset, look.ring_w - 2 * inset, background);
  };
  this->x_ = polar_x(item.angle, radius);
  this->y_ = polar_y(item.angle, radius);
  this->fill_ = part();
  this->level_ = part();
  this->icon_ = canvas.icon(parent, 36, "", style::text(), this->x_, this->y_);
  this->text_ = canvas.label(parent, canvas.text_s, "", style::text(), this->x_, this->y_);
  this->second_ = canvas.label(parent, canvas.text_s, "", style::text(), this->x_, this->y_);
  this->dot_edge_ = canvas.circle(parent, this->x_, this->y_, DOT_R + 2, style::text());
  this->dot_ = canvas.circle(parent, this->x_, this->y_, DOT_R, style::text());
  this->sign_ = canvas.icon(parent, 22, canvas.glyph("plus-minus-variant"), style::muted(), this->x_, this->y_ + 19);
  if (item.disabled) {
    for (lv_obj_t *obj : {this->fill_, this->level_, this->icon_, this->text_, this->second_, this->dot_edge_, this->dot_, this->sign_})
      lv_obj_set_style_opa(obj, 89, 0);  // 35 %
  }
  this->set(item);
}

void PanelSegment::set(const PanelItem &item) {
  const bool leveled = !std::isnan(item.level);
  lv_obj_set_style_arc_color(this->fill_, item.on ? this->palette_.active : this->background_, LV_PART_MAIN);
  lv_obj_set_hidden(this->level_, !leveled);
  if (leveled)
    this->canvas_.set_arc_level(this->level_, item.level, this->palette_.level);
  lv_obj_set_hidden(this->sign_, !item.plus_minus);

  // Beside each other at the top and the bottom, below each other at the sides. Without room for the text there is only
  // the icon.
  const Look &thick = look_of(Lines::THICK);
  const float width = this->canvas_.text_width(item.text.c_str(), this->canvas_.text_s);
  const bool beside = std::fabs(std::cos(this->angle_ * DEG)) > 0.7f;
  const float half = std::fmin(this->width_ / 2, 90.0f);
  const float room = beside ? 2 * (thick.ring_r - thick.ring_w) * std::sin(half * DEG) - 38 : thick.ring_w + 2;
  const bool fits = !item.text.empty() && !item.plus_minus && width <= room;

  // A colour takes the place of the text
  lv_obj_set_hidden(this->dot_, !item.color.has_value());
  lv_obj_set_hidden(this->dot_edge_, !item.color.has_value());
  lv_label_set_text(this->second_, item.second.c_str());
  if (item.color.has_value() || !item.second.empty()) {
    const Font &icon_font = this->canvas_.icon_font(32), &text_font = this->canvas_.text_s;
    lv_label_set_text(this->icon_, item.color.has_value() ? item.icon.c_str() : "");
    lv_label_set_text(this->text_, item.color.has_value() ? "" : item.text.c_str());
    lv_obj_set_style_text_color(this->icon_, this->palette_.active, 0);
    if (item.color.has_value()) {
      const float dx = beside ? 17 : 0, dy = beside ? 0 : 17;
      this->canvas_.set_font(this->icon_, icon_font);
      this->canvas_.move_label(this->icon_, icon_font, this->x_ - dx, this->y_ - dy);
      for (lv_obj_t *obj : {this->dot_, this->dot_edge_})
        lv_obj_align(obj, LV_ALIGN_CENTER, this->canvas_.px(this->x_ + dx - C), this->canvas_.px(this->y_ + dy - C));
      lv_obj_set_style_bg_color(this->dot_, *item.color, 0);
    } else {
      this->canvas_.move_label(this->text_, text_font, this->x_, this->y_ - 14);
      this->canvas_.move_label(this->second_, text_font, this->x_, this->y_ + 14);
    }
    return;
  }

  const Font &icon_font = this->canvas_.icon_font(fits ? 32 : 36);
  this->canvas_.set_font(this->icon_, icon_font);
  lv_label_set_text(this->icon_, item.icon.c_str());
  lv_obj_set_style_text_color(this->icon_,
                              item.on   ? style::on_active()
                              : leveled ? style::text()
                                        : this->palette_.active,
                              0);
  lv_label_set_text(this->text_, fits ? item.text.c_str() : "");
  lv_obj_set_style_text_color(this->text_, item.on ? style::on_active() : style::text(), 0);
  if (!fits) {
    this->canvas_.move_label(this->icon_, icon_font, this->x_, this->y_ - (item.plus_minus ? 12 : 0));
  } else if (beside) {
    this->canvas_.move_label(this->icon_, icon_font, this->x_ - (38 + width) / 2 + 16, this->y_);
    this->canvas_.move_label(this->text_, this->canvas_.text_s, this->x_ + 19, this->y_);
  } else {
    this->canvas_.move_label(this->icon_, icon_font, this->x_, this->y_ - 17);
    this->canvas_.move_label(this->text_, this->canvas_.text_s, this->x_, this->y_ + 17);
  }
}

// ---------------- Center ----------------

PanelCenter::PanelCenter(Canvas &canvas, lv_obj_t *parent, const PanelItem &item)
    : canvas_(canvas), palette_(item.hue), radius_(canvas.panel_look().center_r) {
  if (item.read_only)
    this->palette_.inactive = Palette().inactive;
  this->fill_ = canvas.circle(parent, C, C, this->radius_, this->palette_.inactive);
  // Filled from the bottom up: a window that moves over a full circle
  this->level_ = canvas.layer(parent);
  lv_obj_set_width(this->level_, canvas.px(2 * this->radius_));
  canvas.circle(this->level_, C, C, this->radius_, this->palette_.level);
  if (item.focused)
    canvas.circle_line(parent, this->radius_, style::FOCUS_W, style::text());
  this->second_ = canvas.label(parent, canvas.text_m, "", style::text(), C, 232);
  if (!item.second.empty()) {
    this->icon_ = canvas.icon(parent, 56, "", style::text(), C, 118);
    this->text_ = canvas.label(parent, canvas.text_m, "", style::text(), C, 184);
  } else if (item.color.has_value()) {
    this->icon_ = canvas.icon(parent, 80, "", style::text(), C, C);
    this->text_ = canvas.label(parent, canvas.text_m, "", style::text(), C, 222);
  } else if (item.number.empty()) {
    this->icon_ = canvas.icon(parent, 80, "", style::text(), C, 150);
    this->text_ = canvas.label(parent, canvas.text_m, "", style::text(), C, 222, 180);
  } else {
    this->icon_ = canvas.icon(parent, 64, "", style::text(), C, 138);
    this->text_ = canvas.label(parent, canvas.number_l, "", style::text(), C, 206);
    this->unit_ = canvas.label(parent, canvas.text_m, "", style::text(), C, 206);
  }
  this->sign_ = canvas.icon(parent, 28, canvas.glyph("plus-minus-variant"), style::muted(), C + 62, 120);
  this->set(item);
}

void PanelCenter::set(const PanelItem &item) {
  const bool leveled = !std::isnan(item.level);
  lv_obj_set_style_bg_color(this->fill_, item.on ? this->palette_.active : this->palette_.inactive, 0);
  const int diameter = this->canvas_.px(2 * this->radius_);
  const int height = leveled ? std::lround(diameter * item.level) : 0;
  lv_obj_set_hidden(this->level_, height == 0);
  lv_obj_set_height(this->level_, std::max(height, 1));
  lv_obj_align(this->level_, LV_ALIGN_CENTER, 0, (diameter - height) / 2);
  lv_obj_align(lv_obj_get_child(this->level_, 0), LV_ALIGN_BOTTOM_MID, 0, 0);
  lv_obj_set_hidden(this->sign_, !item.plus_minus);

  lv_label_set_text(this->icon_, item.icon.c_str());
  lv_obj_set_style_text_color(this->icon_,
                              item.on   ? style::on_active()
                              : leveled ? style::text()
                                        : this->palette_.active,
                              0);
  lv_label_set_text(this->second_, item.second.c_str());
  if (item.color.has_value()) {
    lv_obj_set_style_bg_color(this->fill_, *item.color, 0);
    lv_obj_set_style_text_color(this->icon_, Palette::luminance(*item.color) > 0.18f ? style::on_active() : style::text(), 0);
    return;
  }
  if (this->unit_ != nullptr) {
    this->canvas_.set_number(this->text_, this->unit_, item.number, item.unit, C, 206, false, 170);
  } else {
    lv_label_set_text(this->text_, item.text.c_str());
    lv_obj_set_style_text_color(this->text_, item.on ? style::on_active() : style::text(), 0);
  }
}

// ---------------- Layout ----------------

/// Without lines, the background tells two neighbours on the ring apart. They take turns, clockwise from the button.
static bool has_light_shade(const std::vector<PanelItem> &items, const PanelItem &item) {
  auto from_button = [](const PanelItem &i) { return std::fmod(i.angle - style::BUTTON_ANGLE + 360.0f, 360.0f); };
  int before = 0;
  for (const auto &other : items)
    before += !other.center && from_button(other) < from_button(item);
  return before % 2 == 1;
}

/// Is there a later part of the ring on this side? Later ones are drawn on top.
static bool goes_below(const std::vector<PanelItem> &items, size_t index, float edge) {
  for (size_t i = index + 1; i < items.size(); i++) {
    const float distance = std::fabs(std::fmod(edge - items[i].angle + 900.0f, 360.0f) - 180.0f);
    if (!items[i].center && distance <= items[i].width / 2 + 0.5f)
      return true;
  }
  return false;
}

static int background_hue(const PanelItem &item) { return item.read_only ? HUE_NONE : item.hue; }

PanelLayout::PanelLayout(Canvas &canvas, lv_obj_t *parent, const std::vector<PanelItem> &items) {
  const Look &look = canvas.panel_look();
  for (size_t i = 0; i < items.size(); i++) {
    const PanelItem &item = items[i];
    if (item.center) {
      this->parts_.push_back(std::make_unique<PanelCenter>(canvas, parent, item));
    } else if (look.lines == Lines::NONE) {
      this->parts_.push_back(std::make_unique<PanelSegment>(
          canvas, parent, item, Palette::shade(background_hue(item), has_light_shade(items, item)),
          goes_below(items, i, item.angle - item.width / 2), goes_below(items, i, item.angle + item.width / 2)));
    } else {
      this->parts_.push_back(
          std::make_unique<PanelSegment>(canvas, parent, item, Palette(background_hue(item)).inactive, 0, 0));
    }
  }
  if (look.lines != Lines::THIN)
    return;
  for (const auto &item : items) {
    for (const float side : {-item.width / 2, item.width / 2}) {
      if (!item.center)
        canvas.seam(parent, item.angle + side, look.ring_r, look.ring_w);
    }
  }
}

int PanelLayout::item_at(const Canvas &canvas, const std::vector<PanelItem> &items, int x, int y) {
  float dx, dy;
  canvas.to_design(x, y, dx, dy);
  if (in_ring(dx, dy, style::BUTTON_ANGLE, style::BUTTON_DEG))
    return BUTTON;
  // Controls can overlap: the last one is on top
  for (int i = static_cast<int>(items.size()) - 1; i >= 0; i--) {
    const PanelItem &item = items[i];
    if (item.center ? std::hypot(dx - C, dy - C) <= look_of(Lines::THICK).center_r
                    : in_ring(dx, dy, item.angle, item.width))
      return i;
  }
  return NOTHING;
}

}  // namespace esphome::knob_ui
