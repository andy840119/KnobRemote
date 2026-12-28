#include "ring.h"

#include <algorithm>

namespace esphome::knob_ui {

using style::C;

// The full ring of ring-level and the like
static lv_obj_t *full_arc(ContainerOverlay &container, int width, lv_color_t color) {
  const Look &look = container.look();
  return container.ring_part(container.canvas().arc(container.ring(), look.arc_start, look.arc_start + look.arc_sweep,
                                                    look.arc_r, width, color),
                             look.arc_r);
}

// All around, without room for a button
static lv_obj_t *whole_ring(ContainerOverlay &container, lv_color_t color) {
  const Look &look = container.look();
  return container.ring_part(container.canvas().circle_line(container.ring(), look.arc_r, look.arc_w, color),
                             look.arc_r);
}

// ---------------- Pointer ----------------

RingPointer::RingPointer(ContainerOverlay &container)
    : container_(container),
      before_(full_arc(container, container.look().arc_w, style::bg())),
      gap_(full_arc(container, container.look().pointer_w + container.look().pointer_gap_w, style::bg())),
      pointer_(full_arc(container, container.look().pointer_w, style::text())) {}

void RingPointer::set(float level, float before) {
  const Look &look = this->container_.look();
  // All of the pointer stays on the ring, and every step moves it by the same angle
  auto angle = [&look](float at) {
    return std::round(look.arc_start + style::POINTER_DEG / 2.0f +
                      (look.arc_sweep - style::POINTER_DEG) * std::clamp(at, 0.0f, 1.0f));
  };
  auto place = [this](lv_obj_t *arc, float middle, float half) {
    this->container_.canvas().set_angles(arc, middle - half, middle + half);
  };
  const float half = style::POINTER_DEG / 2.0f, middle = angle(level);
  place(this->pointer_, middle, half);
  place(this->gap_, middle, half + look.pointer_gap_deg);
  lv_obj_set_hidden(this->before_, std::isnan(before));
  if (!std::isnan(before))
    place(this->before_, angle(before), style::BEFORE_DEG / 2.0f);
}

// ---------------- Level, progress and spectrum ----------------

RingLevel::RingLevel(ContainerOverlay &container, int hue)
    : canvas_(container.canvas()),
      palette_(hue),
      arc_(full_arc(container, container.look().arc_w, this->palette_.track)),
      pointer_(container) {
  this->set(0);
}

void RingLevel::set(float level, float before) {
  this->canvas_.set_arc_level(this->arc_, level, this->palette_.active);
  this->pointer_.set(level, before);
}

RingProgress::RingProgress(ContainerOverlay &container, int hue, bool whole)
    : canvas_(container.canvas()), palette_(hue) {
  const Look &look = container.look();
  if (!whole) {
    this->arc_ = full_arc(container, look.arc_w, this->palette_.track);
    return;
  }
  // An arc cannot end where it starts, so the track is a circle below it
  whole_ring(container, this->palette_.track);
  this->arc_ = container.ring_part(
      this->canvas_.arc(container.ring(), 0, 359, look.arc_r, look.arc_w, this->palette_.track), look.arc_r);
}

void RingProgress::set(float level) { this->canvas_.set_arc_level(this->arc_, level, this->palette_.active); }

RingSpectrum::RingSpectrum(ContainerOverlay &container) : arc_(colors_(container)), pointer_(container) { this->set(0); }

/// Drawn as one object, because it has many parts
lv_obj_t *RingSpectrum::colors_(ContainerOverlay &container) {
  const int outer = container.look().arc_r;
  lv_obj_t *obj = container.canvas().circle(container.ring(), C, C, outer, style::bg());
  lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
  lv_obj_add_event_cb(obj, draw, LV_EVENT_DRAW_MAIN, &container);
  return container.ring_part(obj, outer);
}

void RingSpectrum::draw(lv_event_t *event) {
  auto *container = static_cast<ContainerOverlay *>(lv_event_get_user_data(event));
  const Look &look = container->look();
  lv_area_t area;
  lv_obj_get_coords(static_cast<lv_obj_t *>(lv_event_get_target(event)), &area);
  lv_draw_arc_dsc_t arc;
  lv_draw_arc_dsc_init(&arc);
  arc.center.x = (area.x1 + area.x2 + 1) / 2;
  arc.center.y = (area.y1 + area.y2 + 1) / 2;
  arc.radius = lv_area_get_width(&area) / 2;
  arc.width = container->canvas().px(look.arc_w);
  auto angle = [&look](int part) { return look.arc_start + look.arc_sweep * part / style::SPECTRUM_PARTS + 270; };
  for (int i = 0; i < style::SPECTRUM_PARTS; i++) {
    arc.start_angle = angle(i) % 360;
    // One degree over the next part, so that no line is visible between them
    arc.end_angle = (angle(i + 1) + (i < style::SPECTRUM_PARTS - 1)) % 360;
    arc.color = style::warm_cool(i / (style::SPECTRUM_PARTS - 1.0f));
    lv_draw_arc(lv_event_get_layer(event), &arc);
  }
}

// ---------------- Spin direction ----------------

RingSpinDirection::RingSpinDirection(ContainerOverlay &container, int hue) : palette_(hue) {
  const Look &look = container.look();
  // Without a gap, the left half goes on below the right one
  const int gap = look.lines == Lines::THICK ? 1 : 0, below = 1 - gap;
  for (int right = 0; right < 2; right++) {
    this->arcs_[right] = container.ring_part(
        container.canvas().arc(container.ring(), right ? 360 + gap : look.arc_start,
                               right ? look.arc_start + look.arc_sweep : 360 - gap + below, look.arc_r, look.arc_w,
                               this->palette_.track),
        look.arc_r);
  }
  if (look.lines == Lines::THIN)
    container.ring_part(container.canvas().seam(container.ring(), 0, look.arc_r, look.arc_w), look.arc_r);
}

void RingSpinDirection::flash(bool right) {
  animate(this, step, right ? 2 : 1, 0, style::SIDE_FLASH_MS, lv_anim_path_step);
}

void RingSpinDirection::stop() { lv_anim_delete(this, step); }

/// lit: 1 for left, 2 for right, 0 for none
void RingSpinDirection::step(void *ring, int32_t lit) {
  auto *self = static_cast<RingSpinDirection *>(ring);
  for (int side = 0; side < 2; side++) {
    lv_obj_set_style_arc_color(self->arcs_[side], lit == side + 1 ? self->palette_.active : self->palette_.track,
                               LV_PART_MAIN);
  }
}

// ---------------- Trigger ----------------

RingTrigger::RingTrigger(ContainerOverlay &container, int hue) : palette_(hue) {
  const Look &look = container.look();
  auto ring = [&](int width, lv_color_t color) {
    return container.ring_part(container.canvas().circle_line(container.ring(), look.arc_r, width, color), look.arc_r);
  };
  this->waiting_ = ring(style::TRIGGER_W, this->palette_.track);
  this->light_ = ring(look.arc_w, this->palette_.active);
  lv_obj_set_hidden(this->light_, true);
}

void RingTrigger::stop() { lv_anim_delete(this, step); }

void RingTrigger::set_waiting(bool waiting) { lv_obj_set_hidden(this->waiting_, !waiting); }

void RingTrigger::play() {
  this->set_waiting(true);
  animate(this, step, 0, style::FLASH_MS, style::FLASH_MS);
}

void RingTrigger::step(void *ring, int32_t ms) {
  auto *self = static_cast<RingTrigger *>(ring);
  const float faded = std::max<float>(ms - static_cast<int32_t>(style::FLASH_FULL_MS), 0) /
                      (style::FLASH_MS - style::FLASH_FULL_MS);
  const lv_opa_t opacity = std::lround(static_cast<float>(LV_OPA_COVER) * (1 - faded));
  lv_obj_set_hidden(self->light_, opacity == 0);
  if (opacity == lv_obj_get_style_border_opa(self->light_, LV_PART_MAIN) && ms > 0)
    return;
  lv_obj_set_style_border_opa(self->light_, opacity, 0);
}

// ---------------- Rotation, meters and lights ----------------

RingRotation::RingRotation(ContainerOverlay &container, int hue)
    : canvas_(container.canvas()), gap_deg_(container.look().pointer_gap_deg) {
  const Look &look = container.look();
  whole_ring(container, Palette(hue).track);
  auto arc = [&](int width, lv_color_t color) {
    return container.ring_part(this->canvas_.arc(container.ring(), 0, 1, look.arc_r, width, color), look.arc_r);
  };
  this->gap_ = arc(look.pointer_w + look.pointer_gap_w, style::bg());
  lv_obj_set_hidden(this->gap_, look.pointer_gap_deg == 0);
  this->pointer_ = arc(look.pointer_w, style::text());
  this->set(0);
}

void RingRotation::set(float degrees) {
  const float half = style::POINTER_DEG / 2.0f, middle = std::round(degrees);
  this->canvas_.set_angles(this->gap_, middle - half - this->gap_deg_, middle + half + this->gap_deg_);
  this->canvas_.set_angles(this->pointer_, middle - half, middle + half);
}

RingMeters::RingMeters(ContainerOverlay &container, int hue) : canvas_(container.canvas()) {
  const Look &look = container.look();
  const Palette palette(hue);
  const float half = style::METER_DEG / 2.0f;
  for (int right = 0; right < 2; right++) {
    const float middle = right ? 90 : 270;
    auto arc = [&](lv_color_t color) {
      return container.ring_part(
          this->canvas_.arc(container.ring(), middle - half, middle + half, look.arc_r, look.arc_w, color), look.arc_r);
    };
    arc(palette.track);
    this->arcs_[right] = arc(palette.active);
  }
  this->set(0, 0);
}

void RingMeters::set(float left, float right) {
  const float half = style::METER_DEG / 2.0f;
  const float lengths[] = {std::clamp(left, 0.0f, 1.0f) * style::METER_DEG,
                           std::clamp(right, 0.0f, 1.0f) * style::METER_DEG};
  for (int side = 0; side < 2; side++)
    lv_obj_set_hidden(this->arcs_[side], lengths[side] < 1);
  this->canvas_.set_angles(this->arcs_[0], 270 - half, 270 - half + lengths[0]);
  this->canvas_.set_angles(this->arcs_[1], 90 + half - lengths[1], 90 + half);
}

RingLights::RingLights(ContainerOverlay &container, int hue, int count) : palette_(hue) {
  for (int i = 0; i < count; i++) {
    const float angle = 360.0f * i / count;
    this->lights_.push_back(container.canvas().circle(container.ring(), polar_x(angle, style::LIGHT_R),
                                                      polar_y(angle, style::LIGHT_R), style::LIGHT_SIZE_R,
                                                      this->palette_.track));
  }
}

void RingLights::set(int index, bool on, lv_color_t color) {
  lv_obj_set_style_bg_color(this->lights_[index], on ? color : this->palette_.track, 0);
}

// ---------------- Alert and waiting ----------------

static void animate_forever(void *var, lv_anim_exec_xcb_t step, int values, uint32_t ms) {
  lv_anim_t anim;
  lv_anim_init(&anim);
  lv_anim_set_var(&anim, var);
  lv_anim_set_exec_cb(&anim, step);
  lv_anim_set_values(&anim, 0, values);
  lv_anim_set_duration(&anim, ms);
  lv_anim_set_repeat_count(&anim, LV_ANIM_REPEAT_INFINITE);
  lv_anim_start(&anim);
}

RingAlert::RingAlert(ContainerOverlay &container, int hue) : palette_(hue) {
  const int outer = container.look().arc_r;
  for (int i = 0; i < 60; i++) {
    this->ticks_.push_back(container.ring_part(
        container.canvas().arc(container.ring(), i * 6 - 1, i * 6 + 1, outer, i % 5 == 0 ? style::ARC_W : 20,
                               this->palette_.active),
        outer));
  }
  animate_forever(this, step, 2, 2 * style::ALERT_FLASH_MS);
}

void RingAlert::stop() { lv_anim_delete(this, step); }

void RingAlert::step(void *ring, int32_t half) {
  auto *self = static_cast<RingAlert *>(ring);
  for (lv_obj_t *tick : self->ticks_)
    lv_obj_set_style_arc_color(tick, half == 0 ? self->palette_.active : self->palette_.track, LV_PART_MAIN);
}

RingWaiting::RingWaiting(ContainerOverlay &container, int hue) : canvas_(container.canvas()), palette_(hue) {
  const int outer = container.look().arc_r;
  this->bars_ = container.ring_part(this->canvas_.circle(container.ring(), C, C, outer, style::bg()), outer);
  lv_obj_set_style_bg_opa(this->bars_, LV_OPA_TRANSP, 0);
  lv_obj_add_event_cb(this->bars_, draw, LV_EVENT_DRAW_MAIN, this);
  animate_forever(this, step, style::WAITING_BARS, style::WAITING_TURN_MS);
}

void RingWaiting::stop() { lv_anim_delete(this, step); }

void RingWaiting::step(void *ring, int32_t first) {
  auto *self = static_cast<RingWaiting *>(ring);
  if (first % style::WAITING_BARS == self->first_)
    return;
  self->first_ = first % style::WAITING_BARS;
  lv_obj_invalidate(self->bars_);
}

void RingWaiting::draw(lv_event_t *event) {
  auto *self = static_cast<RingWaiting *>(lv_event_get_user_data(event));
  lv_area_t area;
  lv_obj_get_coords(self->bars_, &area);
  const float x = (area.x1 + area.x2) / 2.0f, y = (area.y1 + area.y2) / 2.0f, outer = lv_area_get_width(&area) / 2.0f;
  lv_draw_line_dsc_t line;
  lv_draw_line_dsc_init(&line);
  line.width = self->canvas_.px(style::WAITING_W);
  for (int i = 0; i < style::WAITING_BARS; i++) {
    const int behind = (self->first_ - i + style::WAITING_BARS) % style::WAITING_BARS;
    const float share = std::max(0.0f, 1 - static_cast<float>(behind) / (style::WAITING_TAIL + 1));
    const float height = style::WAITING_LOW + (style::WAITING_HIGH - style::WAITING_LOW) * share;
    const float angle = i * 2 * static_cast<float>(M_PI) / style::WAITING_BARS;
    auto point = [&](float radius) {
      lv_point_precise_t p;
      p.x = std::lround(x + radius * std::sin(angle));
      p.y = std::lround(y - radius * std::cos(angle));
      return p;
    };
    line.color = height > style::WAITING_BRIGHT ? self->palette_.active : self->palette_.track;
    line.p1 = point(outer);
    line.p2 = point(outer - self->canvas_.px(height));
    lv_draw_line(lv_event_get_layer(event), &line);
  }
}

// ---------------- Page ----------------

/// Degrees between two ticks, then length and degrees of the others and of the current one. As RingPage::Size.
struct PageTicks {
  int step, length, width, current_length, current_width;
};
static constexpr PageTicks PAGE_TICKS[] = {{11, 20, 4, 40, 8}, {9, 18, 3, 32, 6}, {9, 10, 3, 16, 6}};

RingPage::RingPage(Canvas &canvas, lv_obj_t *parent, Size size, Side side)
    : canvas_(canvas), parent_(parent), size_(size), side_(side) {}
RingPage::RingPage(ContainerOverlay &container, Size size, Side side)
    : canvas_(container.canvas()), container_(&container), parent_(container.ring()), size_(size), side_(side) {}

void RingPage::set(int count, int current) {
  const PageTicks &size = PAGE_TICKS[static_cast<int>(this->size_)];
  const size_t shown = count < 2 ? 0 : std::min(count, style::PAGES_SHOWN);
  while (this->ticks_.size() < shown) {
    lv_obj_t *tick = this->canvas_.arc(this->parent_, 0, 1, style::ARC_R, size.length, style::muted());
    this->ticks_.push_back(this->container_ == nullptr ? tick : this->container_->ring_part(tick, style::ARC_R));
  }
  if (this->current_ != nullptr)
    stop_flash_limit(this->current_);
  this->current_ = nullptr;
  for (size_t i = 0; i < this->ticks_.size(); i++)
    lv_obj_set_hidden(this->ticks_[i], i >= shown);
  const int first = shown == 0 ? 0 : std::clamp<int>(current - (shown - 1 - style::PAGES_AHEAD), 0, count - shown);
  for (size_t i = 0; i < shown; i++) {
    lv_obj_t *tick = this->ticks_[i];
    const bool here = first + static_cast<int>(i) == current;
    const int width = here ? size.current_width : size.width;
    const float offset = (i - (shown - 1) / 2.0f) * size.step;
    // From left to right at the top and the bottom, downwards at the sides
    const float middle = this->side_ == Side::BOTTOM ? 180 - offset
                         : this->side_ == Side::TOP  ? 360 + offset
                         : this->side_ == Side::LEFT ? 270 - offset
                                                     : 90 + offset;
    const float start = std::round(middle - width / 2.0f);
    this->canvas_.set_angles(tick, start, start + width);
    lv_obj_set_style_arc_width(tick, this->canvas_.px(here ? size.current_length : size.length), LV_PART_MAIN);
    lv_obj_set_style_arc_color(tick, here ? style::text() : style::muted(), LV_PART_MAIN);
    if (here)
      this->current_ = tick;
  }
}

void RingPage::flash_limit() {
  if (this->current_ != nullptr)
    knob_ui::flash_limit(this->current_);
}

}  // namespace esphome::knob_ui
