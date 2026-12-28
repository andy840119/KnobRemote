#include "recorder.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>

#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include "esphome/core/version.h"

namespace esphome::knob_remote {

static const char *const TAG = "knob_remote.recorder";

#if defined(__OPTIMIZE_SIZE__)
static constexpr const char *COMPILED_FOR = "size";
#elif defined(__OPTIMIZE__)
static constexpr const char *COMPILED_FOR = "speed";
#else
static constexpr const char *COMPILED_FOR = "debugging";
#endif

void Recorder::start(int seconds, uint32_t refresh_us, bool internal_draw_buffer) {
  if (this->text_ == nullptr)
    this->text_ = RAMAllocator<uint8_t>(RAMAllocator<uint8_t>::ALLOC_EXTERNAL).allocate(CAPACITY);
  if (this->text_ == nullptr) {
    ESP_LOGE(TAG, "Not enough memory for a recording");
    this->state_ = State::FAILED;
    return;
  }
  this->state_ = State::RUNNING;
  this->size_ = 0;
  this->length_ = std::clamp(seconds, 1, MAX_SECONDS) * 1000000;
  this->write_("{\"version\":2,\"esphome\":\"%s\",\"cpu_mhz\":%u,\"compiled_for\":\"%s\",\"refresh_us\":%u,\"draw_buffer\":\"%s\",\n",
               ESPHOME_VERSION,
               (unsigned) (arch_get_cpu_freq_hz() / 1000000), COMPILED_FOR, (unsigned) refresh_us,
               internal_draw_buffer ? "internal" : "psram");
  this->write_("\"columns\":{\"picture\":[\"at_us\",\"draw_us\",\"send_us\",\"wait_us\",\"other_us\",\"pixels\",\"idle_us\",\"blocked_us\"],"
               "\"cpu\":[\"at_us\",\"core_0\",\"core_1\"],\"touch\":[\"at_us\",\"x\",\"y\"]},\n\"rows\":[\n[\"start\",0,\"\",%d]",
               (int) (this->length_ / 1000000));
  this->start_ = micros();
}

void Recorder::stop() {
  if (!this->is_running())
    return;
  this->write_(",\n[\"end\",%u,\"\",0]\n]}\n", (unsigned) this->passed_());
  this->state_ = State::DONE;
}

bool Recorder::loop() {
  if (!this->is_running() || (this->passed_() < this->length_ && this->size_ + 2 * MAX_ROW < CAPACITY))
    return false;
  this->stop();
  return true;
}

void Recorder::add_picture(uint32_t draw, uint32_t send, uint32_t wait, uint32_t other, uint32_t pixels,
                           uint32_t idle, uint32_t blocked) {
  this->write_(",\n[\"picture\",%u,%u,%u,%u,%u,%u,%u,%u]", (unsigned) this->passed_(), (unsigned) draw, (unsigned) send,
               (unsigned) wait, (unsigned) other, (unsigned) pixels, (unsigned) idle, (unsigned) blocked);
}

void Recorder::add_cpu(int core_0, int core_1) {
  this->write_(",\n[\"cpu\",%u,%d,%d]", (unsigned) this->passed_(), core_0, core_1);
}

void Recorder::add_touch(int x, int y) {
  this->write_(",\n[\"touch\",%u,%d,%d]", (unsigned) this->passed_(), x, y);
}

void Recorder::add_event(const char *kind, const char *detail, int value) {
  this->write_(",\n[\"%s\",%u,\"%s\",%d]", kind, (unsigned) this->passed_(), detail, value);
}

uint32_t Recorder::passed_() const { return micros() - this->start_; }

/// Keeps room for the end
void Recorder::write_(const char *format, ...) {
  if (!this->is_running() || this->size_ + MAX_ROW > CAPACITY)
    return;
  va_list values;
  va_start(values, format);
  const int length = vsnprintf(reinterpret_cast<char *>(this->text_ + this->size_), CAPACITY - this->size_, format, values);
  va_end(values);
  if (length > 0)
    this->size_ += std::min<size_t>(length, CAPACITY - this->size_ - 1);
}

}  // namespace esphome::knob_remote
