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

RingPointer::RingPointer(ContainerOverlay &container, Glide::Show on_move)
    : container_(container),
      before_(full_arc(container, container.look().arc_w, style::bg())),
      gap_(full_arc(container, container.look().pointer_w + container.look().pointer_gap_w, style::bg())),
      pointer_(full_arc(container, container.look().pointer_w, style::text())),
      on_move_(std::move(on_move)),
      glide_([this](float level) { this->show_(level); }),
      before_glide_([this](float level) { this->place_(this->before_, this->angle_(level), style::BEFORE_DEG / 2.0f); }) {
  lv_obj_set_hidden(this->before_, true);
  this->show_(0);
}

/// All of the pointer stays on the ring, and every step moves it by the same angle
float RingPointer::angle_(float level) const {
  const Look &look = this->container_.look();
  return std::round(look.arc_start + style::POINTER_DEG / 2.0f +
                    (look.arc_sweep - style::POINTER_DEG) * std::clamp(level, 0.0f, 1.0f));
}

void RingPointer::place_(lv_obj_t *arc, float middle, float half) {
  this->container_.canvas().set_angles(arc, middle - half, middle + half);
}

void RingPointer::set(float level, float before) {
  if (std::isnan(before)) {
    lv_obj_set_hidden(this->before_, true);
  } else if (lv_obj_is_hidden(this->before_)) {
    lv_obj_set_hidden(this->before_, false);
    this->before_glide_.jump(before);
  } else {
    this->before_glide_.to(before);
  }
  // From one end to the other, such as from 23 to 0 o'clock, it does not run over all the others
  if (std::fabs(level - this->glide_.at()) > 0.5f) {
    this->glide_.jump(level);
  } else {
    this->glide_.to(level);
  }
}

void RingPointer::show_(float level) {
  const float half = style::POINTER_DEG / 2.0f, middle = this->angle_(level);
  this->place_(this->pointer_, middle, half);
  this->place_(this->gap_, middle, half + this->container_.look().pointer_gap_deg);
  if (this->on_move_)
    this->on_move_(level);
}

void RingPointer::push_over() {
  if (this->front_pointer_ == nullptr) {
    // The button is above the ring
    const Look &look = this->container_.look();
    auto arc = [&](int width, lv_color_t color) {
      return this->container_.canvas().arc(this->container_.front(), 0, 1, look.arc_r, width, color);
    };
    this->front_gap_ = arc(look.pointer_w + look.pointer_gap_w, style::bg());
    this->front_pointer_ = arc(look.pointer_w, style::text());
  }
  this->push_from_ = this->push_;
  push_step(this, 0);
  this->show_pushed_(true);
  animate(this, push_step, 0, style::PUSH_MS, style::PUSH_MS, lv_anim_path_linear);
}

void RingPointer::push_step(void *pointer, int32_t ms) {
  auto *self = static_cast<RingPointer *>(pointer);
  const float out = static_cast<float>(ms) / style::PUSH_OUT_MS;
  const float back = static_cast<float>(style::PUSH_MS - ms) / (style::PUSH_MS - style::PUSH_OUT_MS);
  self->push_ = out < 1 ? self->push_from_ + (style::PUSH_DEG - self->push_from_) * out : style::PUSH_DEG * back * back;
  const float half = style::POINTER_DEG / 2.0f, middle = self->angle_(1) + self->push_;
  self->place_(self->front_pointer_, middle, half);
  self->place_(self->front_gap_, middle, half + self->container_.look().pointer_gap_deg);
  if (ms >= static_cast<int32_t>(style::PUSH_MS))
    self->show_pushed_(false);
}

void RingPointer::show_pushed_(bool pushed) {
  for (lv_obj_t *obj : {this->front_gap_, this->front_pointer_})
    lv_obj_set_hidden(obj, !pushed);
  for (lv_obj_t *obj : {this->gap_, this->pointer_})
    lv_obj_set_hidden(obj, pushed);
}

void RingPointer::stop_push() {
  if (this->front_pointer_ == nullptr)
    return;
  lv_anim_delete(this, push_step);
  this->show_pushed_(false);
  this->front_gap_ = this->front_pointer_ = nullptr;  // the layer in front is removed first
  this->push_ = 0;
}

// ---------------- Level, progress and spectrum ----------------

RingLevel::RingLevel(ContainerOverlay &container, int hue)
    : canvas_(container.canvas()),
      palette_(hue),
      arc_(full_arc(container, container.look().arc_w, this->palette_.track)),
      pointer_(container, [this](float level) {
        this->canvas_.set_arc_level(this->arc_, level, this->palette_.line);
      }) {}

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

void RingProgress::set(float level) { this->canvas_.set_arc_level(this->arc_, level, this->palette_.line); }

RingSpectrum::RingSpectrum(ContainerOverlay &container, Colors colors)
    : container_(container), colors_(colors), arc_(this->make_arc_()), pointer_(container) {}

/// Drawn as one object, because it has many parts
lv_obj_t *RingSpectrum::make_arc_() {
  const int outer = this->container_.look().arc_r;
  lv_obj_t *obj = this->container_.canvas().circle(this->container_.ring(), C, C, outer, style::bg());
  lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
  lv_obj_add_event_cb(obj, draw, LV_EVENT_DRAW_MAIN, this);
  return this->container_.ring_part(obj, outer);
}

void RingSpectrum::draw(lv_event_t *event) {
  auto *self = static_cast<RingSpectrum *>(lv_event_get_user_data(event));
  const Look &look = self->container_.look();
  lv_area_t area;
  lv_obj_get_coords(static_cast<lv_obj_t *>(lv_event_get_target(event)), &area);
  lv_draw_arc_dsc_t arc;
  lv_draw_arc_dsc_init(&arc);
  arc.center.x = (area.x1 + area.x2 + 1) / 2;
  arc.center.y = (area.y1 + area.y2 + 1) / 2;
  arc.radius = lv_area_get_width(&area) / 2;
  arc.width = self->container_.canvas().px(look.arc_w);
  auto angle = [&look](int part) { return look.arc_start + look.arc_sweep * part / style::SPECTRUM_PARTS + 270; };
  for (int i = 0; i < style::SPECTRUM_PARTS; i++) {
    arc.start_angle = angle(i) % 360;
    // One degree over the next part, so that no line is visible between them
    arc.end_angle = (angle(i + 1) + (i < style::SPECTRUM_PARTS - 1)) % 360;
    const float level = i / (style::SPECTRUM_PARTS - 1.0f);
    arc.color = self->colors_ == Colors::HUES ? color_of_hue(level * 360) : style::warm_cool(level);
    lv_draw_arc(lv_event_get_layer(event), &arc);
  }
}

// ---------------- Ticks ----------------

RingTicks::RingTicks(ContainerOverlay &container, int hue)
    : canvas_(container.canvas()), palette_(hue), outer_(container.look().arc_r) {
  this->ticks_ = container.ring_part(this->canvas_.circle(container.ring(), C, C, this->outer_, style::bg()), this->outer_);
  lv_obj_set_style_bg_opa(this->ticks_, LV_OPA_TRANSP, 0);
  lv_obj_add_event_cb(this->ticks_, draw, LV_EVENT_DRAW_MAIN, this);
  this->pointer_ = std::make_unique<RingPointer>(container);
}

void RingTicks::set(int count, int current, int major) {
  if (count != this->count_ || major != this->major_) {
    this->count_ = count;
    this->major_ = major;
    lv_obj_invalidate(this->ticks_);
  }
  this->pointer_->set(count > 1 ? static_cast<float>(current) / (count - 1) : 0);
}

void RingTicks::draw(lv_event_t *event) {
  auto *self = static_cast<RingTicks *>(lv_event_get_user_data(event));
  lv_area_t area;
  lv_obj_get_coords(self->ticks_, &area);
  const float x = (area.x1 + area.x2) / 2.0f, y = (area.y1 + area.y2) / 2.0f, outer = lv_area_get_width(&area) / 2.0f;
  const Look &look = self->canvas_.overlay_look();
  // The pointer stops in the middle of the first and the last tick
  const float start = look.arc_start + style::POINTER_DEG / 2.0f, sweep = look.arc_sweep - style::POINTER_DEG;
  lv_draw_line_dsc_t line;
  lv_draw_line_dsc_init(&line);
  const float half = self->count_ <= style::TICKS_FEW ? style::TICK_DEG : style::TICK_DEG_MANY;
  line.width = std::lround(2 * outer * std::sin(half * DEG));
  for (int i = 0; i < self->count_; i++) {
    const bool major = i % self->major_ == 0;
    const float angle = (start + sweep * i / std::max(self->count_ - 1, 1)) * DEG;
    auto point = [&](float radius) {
      lv_point_precise_t p;
      p.x = std::lround(x + radius * std::sin(angle));
      p.y = std::lround(y - radius * std::cos(angle));
      return p;
    };
    line.color = major ? self->palette_.line : self->palette_.track;
    line.p1 = point(outer);
    line.p2 = point(outer - self->canvas_.px(major ? look.arc_w : style::TICK_LENGTH));
    lv_draw_line(lv_event_get_layer(event), &line);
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
    lv_obj_set_style_arc_color(self->arcs_[side], lit == side + 1 ? self->palette_.line : self->palette_.track,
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
  this->light_ = ring(look.arc_w, this->palette_.line);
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
    : canvas_(container.canvas()), gap_deg_(container.look().pointer_gap_deg),
      glide_([this](float degrees) { this->show_(degrees); }) {
  const Look &look = container.look();
  whole_ring(container, Palette(hue).track);
  auto arc = [&](int width, lv_color_t color) {
    return container.ring_part(this->canvas_.arc(container.ring(), 0, 1, look.arc_r, width, color), look.arc_r);
  };
  this->gap_ = arc(look.pointer_w + look.pointer_gap_w, style::bg());
  lv_obj_set_hidden(this->gap_, look.pointer_gap_deg == 0);
  this->pointer_ = arc(look.pointer_w, style::text());
  this->show_(0);
}

void RingRotation::set(float degrees, bool now) {
  const float at = this->glide_.at();
  if (now || std::isnan(at)) {
    this->glide_.jump(degrees);
  } else {
    this->glide_.to(at + std::remainder(degrees - at, 360.0f));
  }
}

void RingRotation::show_(float degrees) {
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
    this->arcs_[right] = arc(palette.line);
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

RingAlert::RingAlert(ContainerOverlay &container, int hue) : palette_(hue) {
  const int outer = container.look().arc_r;
  for (int i = 0; i < 60; i++) {
    this->ticks_.push_back(container.ring_part(
        container.canvas().arc(container.ring(), i * 6 - 1, i * 6 + 1, outer, i % 5 == 0 ? style::ARC_W : 20,
                               this->palette_.line),
        outer));
  }
  animate_forever(this, step, 2, 2 * style::ALERT_FLASH_MS);
}

void RingAlert::stop() { lv_anim_delete(this, step); }

void RingAlert::step(void *ring, int32_t half) {
  auto *self = static_cast<RingAlert *>(ring);
  for (lv_obj_t *tick : self->ticks_)
    lv_obj_set_style_arc_color(tick, half == 0 ? self->palette_.line : self->palette_.track, LV_PART_MAIN);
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
    line.color = height > style::WAITING_BRIGHT ? self->palette_.line : self->palette_.track;
    line.p1 = point(outer);
    line.p2 = point(outer - self->canvas_.px(height));
    lv_draw_line(lv_event_get_layer(event), &line);
  }
}

// ---------------- Page ----------------

/// Degrees between two ticks, then length and degrees of the others and of the current one, and where they start. As
/// RingPage::Size.
struct PageTicks {
  int step, length, width, current_length, current_width, outer;
};
static constexpr PageTicks PAGE_TICKS[] = {{11, 20, 4, 40, 8, style::ARC_R},
                                           {9, 18, 3, 32, 6, style::ARC_R},
                                           {9, 10, 3, 16, 6, style::ARC_R},
                                           {10, 8, 3, 16, 6, style::CARD_R - 6}};

RingPage::RingPage(Canvas &canvas, lv_obj_t *parent, Size size, Side side)
    : canvas_(canvas), parent_(parent), size_(size), side_(side) {}
RingPage::RingPage(ContainerOverlay &container, Size size, Side side)
    : canvas_(container.canvas()), container_(&container), parent_(container.ring()), size_(size), side_(side) {}
RingPage::~RingPage() { this->stop(); }

void RingPage::stop() { lv_anim_delete(this, step); }

/// The first page that has a tick, when the row goes on from the first page to this one
float RingPage::first_of_(int current) const {
  return std::max(0, std::min(current - (style::PAGES_SHOWN - 1 - style::PAGES_AHEAD), this->count_ - style::PAGES_SHOWN));
}

void RingPage::set(int count, int current, const std::vector<int> &hues) {
  this->stop();
  this->count_ = count < 2 ? 0 : count;
  this->current_ = current;
  this->hues_ = hues;
  // One more than there are places, for the one that moves out
  while (this->ticks_.size() < static_cast<size_t>(std::min(this->count_, style::PAGES_SHOWN + 1))) {
    const PageTicks &size = PAGE_TICKS[static_cast<int>(this->size_)];
    lv_obj_t *tick = this->canvas_.arc(this->parent_, 0, 1, size.outer, size.length, style::muted());
    this->ticks_.push_back({this->container_ == nullptr ? tick : this->container_->ring_part(tick, size.outer)});
  }
  this->at_ = current;
  this->first_ = this->first_of_(current);
  this->place_();
}

void RingPage::move_to(int current) {
  this->current_ = current;
  this->at_from_ = this->at_;
  this->first_from_ = this->first_;
  animate(this, step, 0, style::PAGE_MS, style::PAGE_MS);
}

void RingPage::step(void *ring, int32_t ms) {
  auto *self = static_cast<RingPage *>(ring);
  const float t = ease_out(static_cast<float>(ms) / style::PAGE_MS);
  self->at_ = self->at_from_ + (self->current_ - self->at_from_) * t;
  self->first_ = self->first_from_ + (self->first_of_(self->current_) - self->first_from_) * t;
  self->place_();
}

void RingPage::place_() {
  const PageTicks &size = PAGE_TICKS[static_cast<int>(this->size_)];
  const float last = std::min(this->count_, style::PAGES_SHOWN) - 1;
  for (size_t slot = 0; slot < this->ticks_.size(); slot++) {
    Tick &tick = this->ticks_[slot];
    stop_flash_limit(tick.arc);
    const int page = static_cast<int>(std::floor(this->first_)) + slot;
    const float spot = page - this->first_, out = std::max({0.0f, -spot, spot - last});
    const bool shown = page < this->count_ && out < 1;
    lv_obj_set_hidden(tick.arc, !shown);
    tick.page = shown ? page : -1;
    if (!shown)
      continue;
    const float near = std::max(0.0f, 1 - std::fabs(page - this->at_));
    const int width = std::lround(size.width + (size.current_width - size.width) * near);
    const float offset = (spot - last / 2) * size.step;
    // From left to right at the top and the bottom, downwards at the sides
    const float middle = this->side_ == Side::BOTTOM ? 180 - offset
                         : this->side_ == Side::TOP  ? 360 + offset
                         : this->side_ == Side::LEFT ? 270 - offset
                                                     : 90 + offset;
    const float start = std::round(middle - width / 2.0f);
    this->canvas_.set_angles(tick.arc, start, start + width);
    if (out != tick.out) {
      tick.out = out;
      const int diameter = this->canvas_.px(2 * (size.outer + out * style::PAGES_OUT));
      lv_obj_set_size(tick.arc, diameter, diameter);
    }
    lv_obj_set_style_arc_width(tick.arc, this->canvas_.px(size.length + (size.current_length - size.length) * near),
                               LV_PART_MAIN);
    lv_color_t color = near > 0.5f ? style::text() : style::muted();
    if (page < static_cast<int>(this->hues_.size()))
      color = style::tint(Palette(this->hues_[page]).line, 0.6f + 0.4f * near);
    lv_obj_set_style_arc_color(tick.arc, color, LV_PART_MAIN);
  }
}

void RingPage::flash_limit() {
  for (const Tick &tick : this->ticks_) {
    if (tick.page == this->current_)
      knob_ui::flash_limit(tick.arc, this->hues_.empty() ? style::text() : Palette(this->hues_[tick.page]).line);
  }
}

}  // namespace esphome::knob_ui
