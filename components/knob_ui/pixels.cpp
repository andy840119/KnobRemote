#include "pixels.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <optional>

#include "esphome/core/helpers.h"

namespace esphome::knob_ui {

namespace {

/// Makes `area` the part that is also in `other`. False when there is none.
bool cut(lv_area_t &area, const lv_area_t &other) {
  area.x1 = std::max(area.x1, other.x1);
  area.y1 = std::max(area.y1, other.y1);
  area.x2 = std::min(area.x2, other.x2);
  area.y2 = std::min(area.y2, other.y2);
  return area.x1 <= area.x2 && area.y1 <= area.y2;
}

/// The part of the picture that LVGL draws now, with 16 bits for each pixel
struct Pixels {
  uint8_t *data;
  uint32_t stride;
  lv_area_t area;  ///< of the data
  lv_area_t clip;  ///< may be changed
  bool swapped;

  static std::optional<Pixels> of(lv_layer_t *layer) {
    // LVGL only collects what to draw. This is drawn at once, so everything below it has to be there.
    while (layer->draw_task_head != nullptr) {
      lv_draw_dispatch_wait_for_request();
      lv_draw_dispatch();
    }
    lv_draw_buf_t *buffer = layer->draw_buf;
    if (buffer == nullptr)
      return {};
    const auto format = static_cast<lv_color_format_t>(buffer->header.cf);
    if (format != LV_COLOR_FORMAT_RGB565 && format != LV_COLOR_FORMAT_RGB565_SWAPPED)
      return {};
    Pixels pixels{buffer->data, buffer->header.stride, layer->buf_area, layer->_clip_area,
                  format == LV_COLOR_FORMAT_RGB565_SWAPPED};
    if (!cut(pixels.clip, layer->buf_area))
      return {};
    return pixels;
  }
  /// Pixel 0 of a row, which can be outside of the data
  uint16_t *row(int y) const {
    return reinterpret_cast<uint16_t *>(this->data + (y - this->area.y1) * this->stride) - this->area.x1;
  }
  uint16_t order(uint16_t color) const { return this->swapped ? __builtin_bswap16(color) : color; }
  /// `share`: of `b`, from 0 to 1
  uint16_t mix(uint16_t a, uint16_t b, float share) const {
    const int part = std::lround(share * 32);
    a = this->order(a);
    b = this->order(b);
    auto channel = [&](int shift, int mask) {
      const int from = (a >> shift) & mask, to = (b >> shift) & mask;
      return (from + (((to - from) * part + 16) >> 5)) << shift;
    };
    return this->order(channel(11, 31) | channel(5, 63) | channel(0, 31));
  }
};

void fill(uint16_t *from, uint16_t *end, uint16_t color) {
  if (from < end && (reinterpret_cast<uintptr_t>(from) & 2) != 0)
    *from++ = color;
  const uint32_t two = color * 0x10001u;
  for (; end - from >= 2; from += 2)
    memcpy(__builtin_assume_aligned(from, 4), &two, 4);
  if (from < end)
    *from = color;
}

}  // namespace

void draw_bands(lv_layer_t *layer, const lv_area_t &screen, const Bands &bands) {
  std::optional<Pixels> pixels = Pixels::of(layer);
  if (!pixels.has_value() || !cut(pixels->clip, screen))
    return;
  const float scale = static_cast<float>(lv_area_get_width(&screen)) / style::CANVAS;
  const float middle_x = (screen.x1 + screen.x2 + 1) / 2.0f, middle_y = (screen.y1 + screen.y2 + 1) / 2.0f;
  const float radius = bands.radius * scale;
  const int left = pixels->clip.x1, right = pixels->clip.x2 + 1;
  // A flat line crosses several pixels of a row
  const float blur = std::fmax(1, std::fabs(bands.lean));
  std::vector<uint16_t> colors;
  for (const lv_color_t &color : bands.colors)
    colors.push_back(pixels->order(lv_color_to_u16(color)));

  for (int y = pixels->clip.y1; y <= pixels->clip.y2; y++) {
    uint16_t *row = pixels->row(y);
    const float up = middle_y - (y + 0.5f);
    int from = left, end = right;
    // Of the circle: `outer` has a part of the pixel in it, `inner` all of it
    int inner_from = from, inner_end = end;
    if (radius > 0) {
      const float outer = (radius + 0.5f) * (radius + 0.5f) - up * up, inner = (radius - 0.5f) * (radius - 0.5f) - up * up;
      if (outer <= 0)
        continue;
      const float outer_half = std::sqrt(outer), inner_half = inner > 0 ? std::sqrt(inner) : 0;
      from = std::max<int>(left, std::floor(middle_x - outer_half));
      end = std::min<int>(right, std::ceil(middle_x + outer_half));
      if (from >= end)
        continue;
      inner_from = std::clamp<int>(std::ceil(middle_x - inner_half), from, end);
      inner_end = std::clamp<int>(std::floor(middle_x + inner_half), inner_from, end);
    }
    // What is below the edge of the circle, to mix it with the colours afterwards
    static constexpr int EDGE = 40;  // enough for a circle of 800 px
    std::array<uint16_t, 2 * EDGE> below;
    inner_from = std::min(inner_from, from + EDGE);
    inner_end = std::max(inner_end, end - EDGE);
    std::copy(row + from, row + inner_from, below.begin());
    std::copy(row + inner_end, row + end, below.begin() + EDGE);

    int start = from;  // up to here, the row is done
    for (size_t i = 0; i < colors.size() && start < end; i++) {
      if (i + 1 == colors.size()) {
        fill(row + start, row + end, colors[i]);
        break;
      }
      const float line = middle_x + (bands.lines[i] - style::C) * scale + up * bands.lean;
      const int first = std::clamp<int>(std::ceil(line - blur / 2 - 0.5f), start, end);
      const int last = std::clamp<int>(std::ceil(line + blur / 2 - 0.5f), first, end);
      fill(row + start, row + first, colors[i]);
      for (int x = first; x < last; x++)
        row[x] = pixels->mix(colors[i], colors[i + 1], std::clamp((x + 0.5f - line) / blur + 0.5f, 0.0f, 1.0f));
      start = last;
    }

    auto soften = [&](int x, uint16_t old) {
      const float inside = radius + 0.5f - std::hypot(x + 0.5f - middle_x, up);
      row[x] = pixels->mix(old, row[x], std::clamp(inside, 0.0f, 1.0f));
    };
    for (int x = from; x < inner_from; x++)
      soften(x, below[x - from]);
    for (int x = inner_end; x < end; x++)
      soften(x, below[EDGE + x - inner_end]);
  }
}

void draw_instead(lv_obj_t *obj, lv_event_cb_t draw, void *user_data, bool covers) {
  static constexpr auto DRAW = static_cast<lv_event_code_t>(LV_EVENT_DRAW_MAIN | LV_EVENT_PREPROCESS);
  lv_obj_add_event_cb(obj, draw, DRAW, user_data);
  lv_obj_add_event_cb(obj, [](lv_event_t *event) { lv_event_stop_processing(event); }, DRAW, nullptr);
  // Never drawn, but it is how LVGL knows that nothing below can be seen
  if (covers)
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
}

// ---------------- Backdrop ----------------

Backdrop::Backdrop(Canvas &canvas, lv_obj_t *parent) : obj_(canvas.layer(parent)), size_(canvas.size()) {
  this->picture_ = RAMAllocator<uint16_t>(RAMAllocator<uint16_t>::ALLOC_EXTERNAL).allocate(this->size_ * this->size_);
  draw_instead(this->obj_, draw, this, true);
  lv_obj_add_event_cb(this->obj_, check_cover, LV_EVENT_COVER_CHECK, this);
}

Backdrop::~Backdrop() {
  lv_obj_delete(this->obj_);
  if (this->picture_ != nullptr)
    RAMAllocator<uint16_t>().deallocate(this->picture_, this->size_ * this->size_);
}

/// Until the picture is complete, LVGL has to draw everything below
void Backdrop::check_cover(lv_event_t *event) {
  const auto *self = static_cast<Backdrop *>(lv_event_get_user_data(event));
  if (self->rows_ < self->size_)
    lv_event_set_cover_res(event, LV_COVER_RES_NOT_COVER);
}

void Backdrop::draw(lv_event_t *event) {
  static_cast<Backdrop *>(lv_event_get_user_data(event))->draw_(lv_event_get_layer(event));
}

void Backdrop::draw_(lv_layer_t *layer) {
  std::optional<Pixels> pixels = this->picture_ == nullptr ? std::nullopt : Pixels::of(layer);
  lv_area_t screen;
  lv_obj_get_coords(this->obj_, &screen);
  if (!pixels.has_value() || !cut(pixels->clip, screen))
    return;
  const lv_area_t &area = pixels->clip;
  const bool complete = this->rows_ == this->size_;
  if (!complete) {
    // The first picture comes in parts, from the top to the bottom
    if (area.x1 != screen.x1 || area.x2 != screen.x2)
      return;
    if (area.y1 == screen.y1)
      this->rows_ = 0;
    if (area.y1 - screen.y1 != this->rows_)
      return;
    this->rows_ = area.y2 + 1 - screen.y1;
  }
  const size_t length = lv_area_get_width(&area) * sizeof(uint16_t);
  for (int y = area.y1; y <= area.y2; y++) {
    uint16_t *kept = this->picture_ + (y - screen.y1) * this->size_ + area.x1 - screen.x1;
    uint16_t *shown = pixels->row(y) + area.x1;
    memcpy(complete ? shown : kept, complete ? kept : shown, length);
  }
}

}  // namespace esphome::knob_ui
