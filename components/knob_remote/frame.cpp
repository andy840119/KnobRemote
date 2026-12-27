#include "frame.h"

#include <algorithm>
#include <cstring>

#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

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
  const size_t row = this->width_ * this->pixel_size_;
  this->picture_ = RAMAllocator<uint8_t>(RAMAllocator<uint8_t>::ALLOC_EXTERNAL).allocate(row * this->height_);
  this->chunk_ = RAMAllocator<uint8_t>(RAMAllocator<uint8_t>::ALLOC_INTERNAL).allocate(row * CHUNK_ROWS);
  if (this->picture_ == nullptr || this->chunk_ == nullptr) {
    ESP_LOGE(TAG, "Not enough memory for a complete picture, so large changes appear in parts");
    return;
  }
  this->areas_.reserve(16);
  if (this->te_pin_ != nullptr) {
    this->te_pin_->setup();
    this->te_pin_->attach_interrupt(Signal::pulse, &this->signal_, gpio::INTERRUPT_RISING_EDGE);
  }
  static Frame *instance;  // LVGL's user data belongs to ESPHome
  instance = this;
  lv_display_set_flush_cb(display, [](lv_display_t *disp, const lv_area_t *area, uint8_t *pixels) {
    instance->collect_(*area, pixels);
    if (lv_display_flush_is_last(disp))
      instance->send_(disp);
    lv_display_flush_ready(disp);
  });
}

void Frame::dump_config() const {
  ESP_LOGCONFIG(TAG, "Complete pictures: %s", YESNO(this->picture_ != nullptr && this->chunk_ != nullptr));
  LOG_PIN("  Refresh signal pin: ", this->te_pin_);
}

void Frame::loop(uint32_t now) {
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
  for (int y = area.y1; y <= area.y2; y++, pixels += length)
    memcpy(this->picture_ + (y * this->width_ + area.x1) * this->pixel_size_, pixels, length);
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

void Frame::send_(lv_display_t *display) {
  // In the order in which the screen reads them
  std::sort(this->areas_.begin(), this->areas_.end(), [this](const lv_area_t &a, const lv_area_t &b) {
    return this->from_bottom_ ? a.y2 > b.y2 : a.y1 < b.y1;
  });
  this->wait_for_beam_();
  for (const lv_area_t &area : this->areas_)
    this->send_area_(display, area);
  this->areas_.clear();
}

/// In chunks, in the same direction as the screen reads. The copy is needed because an area can be narrower than
/// the picture, and because the display driver sends from internal memory without a detour.
void Frame::send_area_(lv_display_t *display, const lv_area_t &area) {
  const size_t length = lv_area_get_width(&area) * this->pixel_size_;
  const int rows = lv_area_get_height(&area);
  for (int done = 0; done < rows; done += CHUNK_ROWS) {
    const int count = std::min(CHUNK_ROWS, rows - done);
    lv_area_t chunk = area;
    chunk.y1 = this->from_bottom_ ? area.y2 + 1 - done - count : area.y1 + done;
    chunk.y2 = chunk.y1 + count - 1;
    for (int i = 0; i < count; i++) {
      memcpy(this->chunk_ + i * length,
             this->picture_ + ((chunk.y1 + i) * this->width_ + chunk.x1) * this->pixel_size_, length);
    }
    lvgl::LvglComponent::static_flush_cb(display, &chunk, this->chunk_);
  }
}

void Frame::wait_for_beam_() {
  if (this->te_pin_ == nullptr || this->areas_.empty())
    return;
  int top = this->height_, bottom = 0;
  for (const lv_area_t &area : this->areas_) {
    top = std::min<int>(top, area.y1);
    bottom = std::max<int>(bottom, area.y2 + 1);
  }
  const int first = this->from_bottom_ ? this->height_ - bottom : top;
  const int end = this->from_bottom_ ? this->height_ - top : bottom;
  Beam beam(this->height_);
  uint32_t at;
  do {  // the interrupt can come between the two
    at = this->signal_.at;
    beam.set(at, this->signal_.period);
  } while (at != this->signal_.at);
  const uint32_t start = micros();
  if (!beam.is_running(start))
    return;
  const uint32_t wait = beam.wait(first, end, start);
  if (wait > 2000)
    delay(wait / 1000 - 1);  // lets other tasks work
  while (micros() - start < wait) {
  }
}

}  // namespace esphome::knob_remote
