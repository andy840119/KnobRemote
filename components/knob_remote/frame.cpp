#include "frame.h"

#include <algorithm>
#include <cstring>
#include <utility>

#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

#ifdef USE_ESP32
#include <esp_memory_utils.h>
#endif

namespace esphome::knob_remote {

static const char *const TAG = "knob_remote.frame";
static constexpr uint32_t REPORT_AFTER_MS = 5000;

void IRAM_ATTR Frame::Signal::pulse(Signal *signal) {
  const uint32_t now = micros();
  signal->period = now - signal->at;
  signal->at = now;
  signal->count = signal->count + 1;
}

void Frame::setup(lvgl::LvglComponent *lvgl) {
  lv_display_t *display = lvgl->get_disp();
  this->width_ = lv_display_get_horizontal_resolution(display);
  this->height_ = lv_display_get_vertical_resolution(display);
  this->pixel_size_ = lv_color_format_get_size(lv_display_get_color_format(display));
  this->swapped_ = lv_display_get_color_format(display) == LV_COLOR_FORMAT_RGB565_SWAPPED;
#ifdef USE_ESP32
  const lv_draw_buf_t *buffer = lv_display_get_buf_active(display);
  this->draw_buffer_internal_ = buffer != nullptr && esp_ptr_internal(buffer->data);
#endif
  const size_t row = this->width_ * this->pixel_size_;
  RAMAllocator<uint8_t> external(RAMAllocator<uint8_t>::ALLOC_EXTERNAL);
  this->picture_ = external.allocate(row * this->height_);
  this->shown_ = external.allocate(row * this->height_);
  this->chunk_ = RAMAllocator<uint8_t>(RAMAllocator<uint8_t>::ALLOC_INTERNAL).allocate(row * CHUNK_ROWS);
  if (this->picture_ == nullptr || this->shown_ == nullptr || this->chunk_ == nullptr) {
    external.deallocate(this->shown_, row * this->height_);
    this->shown_ = nullptr;
    ESP_LOGE(TAG, "Not enough memory for a complete picture, so large changes appear in parts");
    return;
  }
#ifdef KNOB_REMOTE_SENDS_IN_PARALLEL
  // ESPHome and LVGL use the other core. Above the web server, so that a page that loads does not delay a picture.
  this->is_sent_ = xSemaphoreCreateBinary();
  xTaskCreatePinnedToCore(run_task_, "knob_picture", 4096, this, 6, &this->task_, 1 - xPortGetCoreID());
#endif
  memset(this->picture_, 0, row * this->height_);
  memset(this->shown_, 0, row * this->height_);
  this->display_ = display;
  this->areas_.reserve(16);
  if (this->monitor_ != nullptr)
    this->monitor_->setup(this->width_);
  if (this->te_pin_ != nullptr) {
    this->te_pin_->setup();
    this->te_pin_->attach_interrupt(Signal::pulse, &this->signal_, gpio::INTERRUPT_RISING_EDGE);
  }
  static Frame *instance;  // LVGL's user data belongs to ESPHome
  instance = this;
  lv_display_add_event_cb(
      display,
      [](lv_event_t *event) {
        instance->started_before_ = instance->started_;
        instance->started_ = micros();
      },
      LV_EVENT_REFR_START, nullptr);
  lv_display_add_event_cb(
      display,
      [](lv_event_t *event) {
        if (!instance->is_changed_)
          instance->changed_at_ = micros();
        instance->is_changed_ = true;
      },
      LV_EVENT_INVALIDATE_AREA, nullptr);
  lv_display_set_flush_cb(display, [](lv_display_t *disp, const lv_area_t *area, uint8_t *pixels) {
    instance->collect_(*area, pixels);
    if (lv_display_flush_is_last(disp))
      instance->hand_over_(true);
    lv_display_flush_ready(disp);
  });
}

void Frame::dump_config() const {
  ESP_LOGCONFIG(TAG, "Complete pictures: %s", YESNO(this->shown_ != nullptr));
  ESP_LOGCONFIG(TAG, "  LVGL draws in: %s memory", this->draw_buffer_internal_ ? "internal" : "external");
  LOG_PIN("  Refresh signal pin: ", this->te_pin_);
}

void Frame::loop(uint32_t now) {
  this->finish_(false);
  if (this->has_monitor_() && this->monitor_->needs_update(now))
    this->hand_over_(false);
  if (this->reported_ || this->te_pin_ == nullptr || now < REPORT_AFTER_MS)
    return;
  this->reported_ = true;
  Beam beam(this->height_);
  beam.set(this->signal_.at, this->signal_.period);
  if (beam.is_running(micros())) {
    ESP_LOGI(TAG, "Refresh signal found: one picture every %.1f ms", this->signal_.period / 1000.0f);
  } else {
    ESP_LOGW(TAG, "No usable refresh signal (%u pulses, last after %u us), so tearing is possible",
             (unsigned) this->signal_.count, (unsigned) this->signal_.period);
  }
}

void Frame::collect_(const lv_area_t &area, const uint8_t *pixels) {
  const size_t length = lv_area_get_width(&area) * this->pixel_size_;
  const bool has_monitor = this->has_monitor_();
  for (int y = area.y1; y <= area.y2; y++, pixels += length) {
    uint8_t *row = this->picture_ + y * this->width_ * this->pixel_size_;
    int from = area.x2 + 1, to = from;  // the part that belongs to the monitor
    if (has_monitor) {
      this->monitor_->covered(y, from, to);
      from = std::clamp<int>(from, area.x1, area.x2 + 1);
      to = std::clamp<int>(to, from, area.x2 + 1);
    }
    memcpy(row + area.x1 * this->pixel_size_, pixels, (from - area.x1) * this->pixel_size_);
    memcpy(row + to * this->pixel_size_, pixels + (to - area.x1) * this->pixel_size_, (area.x2 + 1 - to) * this->pixel_size_);
  }
  // LVGL draws an area from top to bottom, so the next part usually continues the last one
  if (!this->areas_.empty()) {
    lv_area_t &last = this->areas_.back();
    if (last.x1 == area.x1 && last.x2 == area.x2 && last.y2 + 1 == area.y1) {
      last.y2 = area.y2;
      return;
    }
  }
  this->areas_.push_back(area);
}

bool Frame::has_monitor_() const {
  return this->monitor_ != nullptr && this->monitor_->is_on() && this->picture() != nullptr;
}

/// Both pictures are the same, except where the last one was drawn. Copies those places, but not what is drawn again.
void Frame::catch_up_() {
  const size_t length = this->width_ * this->pixel_size_;
  const bool has_monitor = this->has_monitor_();
  for (const lv_area_t &missing : this->sending_.areas) {
    for (int y = missing.y1; y <= missing.y2; y++) {
      auto copy = [&](int from, int to) {
        if (from < to)
          memcpy(this->picture_ + y * length + from * this->pixel_size_, this->shown_ + y * length + from * this->pixel_size_,
                 (to - from) * this->pixel_size_);
      };
      int monitor_from = this->width_, monitor_to = this->width_;  // collect_() leaves it out
      if (has_monitor)
        this->monitor_->covered(y, monitor_from, monitor_to);
      for (int x = missing.x1; x <= missing.x2;) {
        // Up to where the next new place starts, and then on after it
        int next = missing.x2 + 1, after = next;
        for (const lv_area_t &area : this->areas_) {
          if (y < area.y1 || y > area.y2)
            continue;
          for (const auto &[from, to] : {std::pair<int, int>{area.x1, std::min<int>(area.x2 + 1, monitor_from)},
                                         {std::max<int>(area.x1, monitor_to), area.x2 + 1}}) {
            if (from < to && to > x && std::max(from, x) < next) {
              next = std::max(from, x);
              after = to;
            }
          }
        }
        copy(x, next);
        x = after;
      }
    }
  }
}

/// The picture is complete
void Frame::hand_over_(bool is_picture) {
  if (is_picture && this->areas_.empty())
    return;
  this->catch_up_();
  if (this->has_monitor_()) {
    std::vector<Monitor::Area> &changed = this->monitor_areas_;
    changed.clear();
    if (is_picture)
      this->monitor_->begin_picture(millis());
    this->monitor_->draw(reinterpret_cast<uint16_t *>(this->picture_), this->swapped_, changed);
    // LVGL often sends the same place anyway
    const size_t drawn_areas = this->areas_.size();
    for (const Monitor::Area &area : changed) {
      const bool is_sent = std::any_of(this->areas_.begin(), this->areas_.begin() + drawn_areas, [&](const lv_area_t &other) {
        return other.x1 <= area.x1 && other.y1 <= area.y1 && other.x2 >= area.x2 - 1 && other.y2 >= area.y2 - 1;
      });
      if (!is_sent)
        this->areas_.push_back({area.x1, area.y1, area.x2 - 1, area.y2 - 1});
    }
  }
  if (this->areas_.empty())
    return;
  const uint32_t drawn = micros();
  this->finish_(true);

  // After the last picture, there was nothing to do until something changed and LVGL's time for the next one came
  const uint32_t gap = this->started_ - this->released_;
  const int32_t due = this->started_before_ + LV_DEF_REFR_PERIOD * 1000 - this->released_;
  const int32_t changed = this->is_changed_ ? this->changed_at_ - this->released_ : 0;
  const uint32_t idle = std::min<uint32_t>(std::max<int32_t>({due, changed, 0}), gap);
  std::swap(this->picture_, this->shown_);
  std::swap(this->areas_, this->sending_.areas);
  this->areas_.clear();
  this->sending_.is_picture = is_picture;
  this->sending_.times = {.draw = drawn - this->started_, .send = 0, .wait = 0, .other = gap - idle, .idle = idle};
  this->is_sending_ = true;
#ifdef KNOB_REMOTE_SENDS_IN_PARALLEL
  this->sending_.times.blocked = micros() - drawn;
  xTaskNotifyGive(this->task_);
#else
  this->send_();
  this->sending_.times.blocked = micros() - drawn;
  this->finish_(true);
#endif
  if (!is_picture)
    return;
  this->sent_++;
  this->is_changed_ = false;
  this->released_ = micros();
}

/// Counts the picture that was sent. `wait`: until it is sent, or else only when it is.
void Frame::finish_(bool wait) {
  if (!this->is_sending_)
    return;
#ifdef KNOB_REMOTE_SENDS_IN_PARALLEL
  if (xSemaphoreTake(this->is_sent_, wait ? portMAX_DELAY : 0) != pdTRUE)
    return;
#endif
  this->is_sending_ = false;
  if (!this->sending_.is_picture)
    return;
  const Monitor::Times &times = this->sending_.times;
  if (this->monitor_ != nullptr)
    this->monitor_->add(times);
  this->statistics_.draw += times.draw;
  this->statistics_.send += times.send;
  this->statistics_.wait += times.wait;
  this->statistics_.other += times.other;
  this->statistics_.pictures++;
  this->statistics_.torn += this->sending_.torn;
  this->statistics_.longest = std::max(this->statistics_.longest, times.send);
}

#ifdef KNOB_REMOTE_SENDS_IN_PARALLEL
void Frame::run_task_(void *frame) {
  auto *self = static_cast<Frame *>(frame);
  while (true) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    self->send_();
    xSemaphoreGive(self->is_sent_);
  }
}
#endif

/// Goes over the picture once, in the direction in which the screen reads it, and sends all areas in the same rows
/// together. One area after the other would go back to rows that the screen may be reading by then. Runs in its own
/// task, so it uses nothing that hand_over_() changes meanwhile.
void Frame::send_() {
  const std::vector<lv_area_t> &areas = this->sending_.areas;
  const uint32_t began = micros();
  int top = this->height_, bottom = 0;
  for (const lv_area_t &area : areas) {
    top = std::min<int>(top, area.y1);
    bottom = std::max<int>(bottom, area.y2 + 1);
  }
  // Rows in the order of the screen
  auto in_order = [this](int row) { return this->from_bottom_ ? this->height_ - 1 - row : row; };
  const int one = in_order(top), other = in_order(bottom - 1);
  this->wait_for_beam_(std::min(one, other), std::max(one, other) + 1);

  const Beam beam = this->beam_();
  const uint32_t start = micros();
  const bool check = beam.is_running(start);
  int picture = 0;
  uint32_t pixels = 0;
  bool torn = false, first = true;
  const int first_band = top / CHUNK_ROWS, last_band = (bottom - 1) / CHUNK_ROWS;
  for (int i = 0; i <= last_band - first_band; i++) {
    const int band = this->from_bottom_ ? last_band - i : first_band + i;
    for (const lv_area_t &area : areas) {
      lv_area_t part = area;
      part.y1 = std::max<int>(area.y1, band * CHUNK_ROWS);
      part.y2 = std::min<int>(area.y2, (band + 1) * CHUNK_ROWS - 1);
      if (part.y1 > part.y2)
        continue;
      const uint32_t before = micros();
      this->send_part_(this->display_, part);
      const uint32_t after = micros();
      pixels += lv_area_get_size(&part);
      for (const int row : {part.y1, part.y2}) {
        for (const uint32_t time : {before, after}) {
          const int shown_in = check ? beam.first_picture(in_order(row), time) : 0;
          picture = first ? shown_in : picture;
          first = false;
          torn |= shown_in != picture;
        }
      }
    }
  }
  this->sending_.torn = torn;
  this->sending_.times.pixels = pixels;
  this->sending_.times.wait = start - began;
  this->sending_.times.send = micros() - start;
}

/// The copy is needed because an area can be narrower than the picture, and because the display driver sends from
/// internal memory without a detour.
void Frame::send_part_(lv_display_t *display, const lv_area_t &part) {
  const size_t length = lv_area_get_width(&part) * this->pixel_size_;
  for (int y = part.y1; y <= part.y2; y++) {
    memcpy(this->chunk_ + (y - part.y1) * length,
           this->shown_ + (y * this->width_ + part.x1) * this->pixel_size_, length);
  }
  lvgl::LvglComponent::static_flush_cb(display, &part, this->chunk_);
}

Beam Frame::beam_() const {
  Beam beam(this->height_);
  uint32_t at;
  do {  // the interrupt can come between the two
    at = this->signal_.at;
    beam.set(at, this->signal_.period);
  } while (at != this->signal_.at);
  return beam;
}

uint32_t Frame::refresh_period() const {
  return this->beam_().is_running(micros()) ? this->signal_.period : 0;
}

void Frame::wait_for_beam_(int first, int end) {
  if (this->te_pin_ == nullptr || !this->in_step_)
    return;
  // Another task can make the wait too long, so look again afterwards
  for (int tries = 0; tries < 3; tries++) {
    const Beam beam = this->beam_();
    const uint32_t start = micros();
    const uint32_t wait = beam.is_running(start) ? beam.wait(first, end, start) : 0;
    if (wait == 0)
      return;
    if (wait > 2000)
      delay(wait / 1000 - 1);  // lets other tasks work
    while (micros() - start < wait) {
    }
  }
}

}  // namespace esphome::knob_remote
