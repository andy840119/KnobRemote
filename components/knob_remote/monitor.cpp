#include "monitor.h"

#include <algorithm>
#include <cstring>

#include "esphome/core/hal.h"

#ifdef USE_ESP32
#include <esp_ipc.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#else
#include <ctime>
#endif

namespace esphome::knob_remote {

static constexpr uint32_t REST_US = 100000;    ///< longer without a picture: nothing moved
static constexpr uint32_t NUMBERS_US = 250000;  ///< so that they can be read
static constexpr uint32_t SAMPLE_MS = 100;
static constexpr uint32_t CHART_US = 40000;  ///< the height of the chart
static constexpr uint32_t SCREEN_US = 1000000 / 60;

static constexpr int TOP = 8, TEXT = 2;  ///< TEXT: px of the screen for each dot of the characters
static constexpr int CHAR_W = 6 * TEXT, CHAR_H = 7 * TEXT;
static constexpr int CHART_TOP = TOP + CHAR_H + 10, CHART_H = 28;
static constexpr int NUMBERS_TOP = CHART_TOP + CHART_H + 2;
static constexpr int GAP = 8;

// RGB565. The web page explains them, see frames.ts.
static constexpr uint16_t rgb(uint32_t color) {
  return ((color >> 8) & 0xF800) | ((color >> 5) & 0x07E0) | ((color >> 3) & 0x001F);
}
static constexpr uint16_t BLACK = 0, WHITE = 0xFFFF, GREY = rgb(0x8A9099);
static constexpr uint16_t DRAW = rgb(0x338CED), SEND = rgb(0xE76624), WAIT = rgb(0x00A888), OTHER = rgb(0xD28E05);
static constexpr uint16_t CPU[] = {rgb(0xE24D8B), rgb(0x9887EF)};

/// 5 x 7 dots, one byte for each row
struct Glyph {
  char character;
  uint8_t rows[7];
};
static constexpr Glyph GLYPHS[] = {
    {'0', {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}}, {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'2', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}}, {'3', {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E}},
    {'4', {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}}, {'5', {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}},
    {'6', {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}}, {'7', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
    {'8', {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}}, {'9', {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}},
    {'f', {0x06, 0x09, 0x08, 0x1C, 0x08, 0x08, 0x08}}, {'p', {0x00, 0x00, 0x1E, 0x11, 0x1E, 0x10, 0x10}},
    {'s', {0x00, 0x00, 0x0E, 0x10, 0x0E, 0x01, 0x1E}}, {'m', {0x00, 0x00, 0x1A, 0x15, 0x15, 0x11, 0x11}},
    {'%', {0x18, 0x19, 0x02, 0x04, 0x08, 0x13, 0x03}}, {'-', {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}},
};

struct Monitor::Target {
  uint16_t *picture;
  int width;
  bool swapped;

  /// Up to, but not including, `x2` and `y2`
  void fill(int x1, int y1, int x2, int y2, uint16_t color) const {
    if (this->swapped)
      color = __builtin_bswap16(color);
    for (int y = y1; y < y2; y++)
      std::fill(this->picture + y * this->width + x1, this->picture + y * this->width + x2, color);
  }
  /// `x` is the middle
  void text(int x, int y, const std::string &text, uint16_t color = WHITE) const {
    x -= (static_cast<int>(text.size()) * CHAR_W - TEXT) / 2;
    for (const char character : text) {
      for (const Glyph &glyph : GLYPHS) {
        if (glyph.character != character)
          continue;
        for (int row = 0; row < 7; row++) {
          for (int dot = 0; dot < 5; dot++) {
            if ((glyph.rows[row] >> (4 - dot)) & 1)
              this->fill(x + dot * TEXT, y + row * TEXT, x + (dot + 1) * TEXT, y + (row + 1) * TEXT, color);
          }
        }
      }
      x += CHAR_W;
    }
  }
};

// ---------------- Measuring ----------------

void Monitor::add(Times times) {
  if (!this->is_measuring())
    return;
  this->recorder_.add_picture(times.draw, times.send, times.wait, times.other, times.pixels);
  const bool first = times.other > REST_US;
  if (first) {
    times.other = 0;
    this->current_ = {};
    this->recent_ = this->recent_us_ = 0;
  }
  this->times_[this->count_++ % PICTURES] = times;
  if (first)
    return;
  const uint32_t total = times.total();
  Movement &movement = this->current_;
  movement.pictures++;
  movement.longest = std::max(movement.longest, total);
  movement.draw += times.draw;
  movement.send += times.send;
  movement.wait += times.wait;
  movement.other += times.other;
  if (movement.pictures >= MIN_MOVEMENT)
    this->movement_ = movement;
  this->recent_++;
  this->recent_us_ += total;
  if (this->recent_us_ < NUMBERS_US)
    return;
  this->fps_ = (this->recent_ * 1000000 + this->recent_us_ / 2) / this->recent_us_;
  this->ms_ = (this->recent_us_ / this->recent_ + 500) / 1000;
  this->recent_ = this->recent_us_ = 0;
}

void Monitor::loop(uint32_t now) {
  const bool wanted = this->recorder_.is_running() || (this->is_on() && this->shown_.cpu);
  if (!wanted || now - this->sampled_at_ < SAMPLE_MS)
    return;
  std::array<uint32_t, CORES> idle{};  // µs, of each core
#ifdef USE_ESP32
#if configGENERATE_RUN_TIME_STATS
  this->cores_ = std::min<int>(portNUM_PROCESSORS, CORES);
  for (int core = 0; core < this->cores_; core++) {
    // The time of a task is only counted when another one takes over, so interrupt the other core
    if (core != xPortGetCoreID())
      esp_ipc_call_blocking(core, [](void *) {}, nullptr);
    idle[core] = ulTaskGetIdleRunTimeCounterForCore(core);
  }
#endif
  const uint32_t at = micros();
#else
  const uint32_t at = micros();
  idle[0] = at - static_cast<uint32_t>(static_cast<uint64_t>(clock()) * 1000000 / CLOCKS_PER_SEC);
#endif
  const uint32_t passed = at - this->idle_at_;
  // The first time, there is nothing to compare with
  if (now - this->sampled_at_ < 10 * SAMPLE_MS && passed > 0) {
    auto &sample = this->cpu_[this->samples_++ % SAMPLES];
    for (int i = 0; i < this->cores_; i++) {
      const uint32_t resting = std::min(idle[i] - this->idle_[i], passed);
      sample[i] = 100 - static_cast<uint64_t>(resting) * 100 / passed;
    }
    this->recorder_.add_cpu(sample[0], this->cores_ > 1 ? sample[1] : -1);
  }
  this->idle_ = idle;
  this->idle_at_ = at;
  this->sampled_at_ = now;
}

// ---------------- Drawing ----------------

Monitor::Area Monitor::draw(uint16_t *picture, int width, bool swapped) {
  const Target target{picture, width, swapped};
  const int middle = width / 2;
  const std::string fps = this->fps_ < 0 ? "-" : std::to_string(this->fps_);
  target.fill(middle - 40, TOP - 2, middle + 40, CHART_TOP - 2, BLACK);
  target.text(middle, TOP, fps + " fps");
  if (!this->shown_.chart && !this->shown_.cpu)
    return {middle - 40, TOP - 2, middle + 39, CHART_TOP - 3};

  const int chart = this->shown_.chart ? PICTURES * BAR : 0, cpu = this->shown_.cpu ? SAMPLES * BAR : 0;
  const int size = chart + cpu + (chart > 0 && cpu > 0 ? GAP : 0);
  const int left = (middle - size / 2) & ~1;
  const int bottom = NUMBERS_TOP + CHAR_H + 2;
  target.fill(left - 2, CHART_TOP - 2, left + size + 2, bottom, BLACK);
  if (this->shown_.chart)
    this->draw_chart_(target, left, CHART_TOP);
  if (this->shown_.cpu)
    this->draw_cpu_(target, left + size - cpu, CHART_TOP);
  return {std::min(left - 2, middle - 40), TOP - 2, std::max(left + size + 1, middle + 39), bottom - 1};
}

/// One bar for each picture, the newest one on the right
void Monitor::draw_chart_(const Target &target, int left, int top) const {
  const int shown = std::min<uint32_t>(this->count_, PICTURES), end = top + CHART_H;
  for (int i = 0; i < shown; i++) {
    const Times &times = this->times_[(this->count_ - shown + i) % PICTURES];
    const int x = left + (PICTURES - shown + i) * BAR;
    uint32_t sum = 0;
    int from = end;
    auto part = [&](uint32_t us, uint16_t color) {
      sum += us;
      const int to = end - std::min<int>(sum * CHART_H / CHART_US, CHART_H);
      target.fill(x, to, x + BAR, from, color);
      from = to;
    };
    part(times.draw, DRAW);
    part(times.send, SEND);
    part(times.wait, WAIT);
    part(times.other, OTHER);
  }
  // 60 and 30 pictures per second
  for (const uint32_t us : {SCREEN_US, 2 * SCREEN_US}) {
    const int y = end - us * CHART_H / CHART_US;
    for (int x = left; x < left + PICTURES * BAR; x += 4)
      target.fill(x, y, x + 2, y + 1, WHITE);
  }
  target.text(left + PICTURES * BAR / 2, NUMBERS_TOP, (this->ms_ < 0 ? "-" : std::to_string(this->ms_)) + " ms");
}

/// A row for each core
void Monitor::draw_cpu_(const Target &target, int left, int top) const {
  const int shown = std::min<uint32_t>(this->samples_, SAMPLES), height = CHART_H / this->cores_ - 1;
  std::string text;
  for (int core = 0; core < this->cores_; core++) {
    const int end = top + (core + 1) * (height + 1);
    int sum = 0;
    const int recent = std::min(shown, 5);  // half a second, so that the number can be read
    for (int i = 0; i < shown; i++) {
      const int percent = this->cpu_[(this->samples_ - shown + i) % SAMPLES][core];
      const int x = left + (SAMPLES - shown + i) * BAR;
      target.fill(x, end - 1 - percent * (height - 1) / 100, x + BAR, end - 1, CPU[core]);
      sum += i >= shown - recent ? percent : 0;
    }
    target.fill(left, end - 1, left + SAMPLES * BAR, end, GREY);
    text += (core > 0 ? " " : "") + (recent == 0 ? std::string("-") : std::to_string(sum / recent)) + "%";
  }
  // Both cores at 100 % are too wide for the chart
  if (text.size() * CHAR_W > SAMPLES * BAR)
    text.erase(std::remove(text.begin(), text.end(), '%'), text.end());
  target.text(left + SAMPLES * BAR / 2, NUMBERS_TOP, text);
}

}  // namespace esphome::knob_remote
