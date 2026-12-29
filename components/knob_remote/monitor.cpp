#include "monitor.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include <lvgl.h>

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
static constexpr uint32_t MOVEMENT_US = 1000000;  ///< while everything is drawn all the time, nothing else ends it
static constexpr uint32_t SAMPLE_MS = 100;
static constexpr uint32_t LIGHT_MS = 300;    ///< the light stays on, so that a single picture can be seen
static constexpr uint32_t RESTING_MS = 1000;  ///< between two updates while nothing is drawn
static constexpr uint32_t CHART_US = 40000;  ///< the height of the chart
static constexpr uint32_t SCREEN_US = 1000000 / 60;

// px of the real screen, and from its middle. Everything has to stay in the circle.
static constexpr int TOP = 34, BOTTOM = 160, CPU_BOTTOM = 118, HALF = 114;  ///< HALF: of the width
static constexpr int CHART_TOP = 56, CHART_END = 92, CHART_WIDTH = 216;
static constexpr int NEXT = 3;  ///< empty bars after the newest one
static constexpr int MARK = 4;  ///< the height below the chart
static constexpr int CPU_MIDDLE = 80, TIMES_MIDDLE = -33;  ///< of the two halves, when both are shown
static constexpr int ROW = 15;
static constexpr int TOTAL_ROW = 40, TABLE_ROW = 100, SENT_ROW = 145;  ///< the top of the digits
static constexpr int CAP = 10;  ///< the height of the digits

// RGB565. The web page explains them, see web/src/debug/.
static constexpr uint16_t rgb(uint32_t color) {
  return ((color >> 8) & 0xF800) | ((color >> 5) & 0x07E0) | ((color >> 3) & 0x001F);
}
static constexpr uint16_t BLACK = 0, WHITE = 0xFFFF, GREY = rgb(0x8A9099), DARK = rgb(0x2A2F36);
static constexpr uint16_t DRAW = rgb(0x338CED), SEND = rgb(0xE76624), WAIT = rgb(0x00A888), OTHER = rgb(0xD28E05);
static constexpr uint16_t LIGHT = rgb(0x35D07F);
static constexpr uint16_t CPU[] = {rgb(0xE24D8B), rgb(0x9887EF)};

/// (0, 0) is the middle of the screen
struct Monitor::Target {
  uint16_t *picture;
  int size;
  bool swapped;
  std::vector<Area> &changed;

  /// Up to, but not including, `x2` and `y2`
  void fill(int x1, int y1, int x2, int y2, uint16_t color) const {
    if (this->swapped)
      color = __builtin_bswap16(color);
    const int middle = this->size / 2;
    for (int y = middle + y1; y < middle + y2; y++)
      std::fill(this->picture + y * this->size + middle + x1, this->picture + y * this->size + middle + x2, color);
  }
  /// The screen needs even numbers
  void send(int x1, int y1, int x2, int y2) const {
    const int middle = this->size / 2;
    this->changed.push_back({(middle + x1) & ~1, (middle + y1) & ~1, (middle + x2 + 1) & ~1, (middle + y2 + 1) & ~1});
  }
  /// On black. `x` is the middle, or the left side, and `y` the top of the digits.
  void text(int x, int y, const std::string &text, uint16_t color = WHITE, bool from_left = false) const {
    static lv_draw_buf_t *const bitmap = lv_draw_buf_create(32, 32, LV_COLOR_FORMAT_A8, LV_STRIDE_AUTO);
    const lv_font_t *font = LV_FONT_DEFAULT;
    if (bitmap == nullptr)
      return;
    if (!from_left) {
      int width = 0;
      for (const char character : text)
        width += lv_font_get_glyph_width(font, character, 0);
      x -= width / 2;
    }
    for (const char character : text) {
      lv_font_glyph_dsc_t glyph{};
      if (!lv_font_get_glyph_dsc(font, &glyph, character, 0) || glyph.box_w > 32 || glyph.box_h > 32)
        continue;
      if (glyph.box_w > 0 && glyph.box_h > 0 && lv_font_get_glyph_bitmap(&glyph, bitmap) != nullptr) {
        const int left = x + glyph.ofs_x, top = y + CAP - glyph.ofs_y - glyph.box_h;
        const uint32_t stride = lv_draw_buf_width_to_stride(glyph.box_w, LV_COLOR_FORMAT_A8);
        for (int row = 0; row < glyph.box_h; row++) {
          const uint8_t *cover = bitmap->data + row * stride;
          for (int column = 0; column < glyph.box_w; column++) {
            if (cover[column] != 0)
              this->fill(left + column, top + row, left + column + 1, top + row + 1, shade(color, cover[column]));
          }
        }
      }
      lv_font_glyph_release_draw_data(&glyph);
      x += glyph.adv_w;
    }
  }
  static uint16_t shade(uint16_t color, int part) {
    auto channel = [&](int shift, int mask) { return (((color >> shift) & mask) * part + 127) / 255 << shift; };
    return channel(11, 31) | channel(5, 63) | channel(0, 31);
  }
};

void Monitor::set_shown(const Shown &shown) {
  if (!this->is_measuring())
    this->forget();
  this->shown_ = shown;
  this->restart_();
}

void Monitor::forget() {
  this->current_ = this->movement_ = this->recent_ = {};
  this->tearing_ = {};
}

void Monitor::restart_() {
  this->restarted_ = true;
  this->count_ = this->drawn_ = 0;
  this->fps_ = -1;
  this->samples_ = this->samples_drawn_ = 0;
}

// ---------------- Measuring ----------------

void Monitor::Movement::add(const Times &times) {
  this->pictures++;
  this->longest = std::max(this->longest, times.busy());
  this->draw += times.draw;
  this->send += times.send;
  this->wait += times.wait;
  this->other += times.other;
  this->idle += times.idle;
  this->blocked += times.blocked;
}

void Monitor::add(Times times) {
  if (!this->is_measuring())
    return;
  this->recorder_.add_picture(times.draw, times.send, times.wait, times.other, times.pixels, times.idle, times.blocked);
  this->tearing_.pictures++;
  this->tearing_.torn += times.torn;
  const bool first = times.other + times.idle > REST_US;
  if (first) {
    times.other = times.idle = 0;
    this->current_ = this->recent_ = {};
  }
  this->bars_[this->count_++ % BARS] = {times, first, this->marked_};
  this->marked_ = false;
  if (first)
    return;
  this->current_.add(times);
  if (this->redrawing_) {
    if (this->current_.total() >= MOVEMENT_US)
      this->movement_ = std::exchange(this->current_, {});
  } else if (this->current_.pictures >= MIN_MOVEMENT) {
    this->movement_ = this->current_;
  }
  this->recent_.add(times);
  if (this->recent_.total() < NUMBERS_US)
    return;
  this->fps_ = (this->recent_.pictures * 1000000 + this->recent_.total() / 2) / this->recent_.total();
  this->numbers_changed_ = true;
  this->recent_ = {};
}

void Monitor::begin_picture(uint32_t now) {
  if (this->resting_) {
    const uint32_t passed = now - this->picture_at_;
    this->fps_ = (1000 + passed / 2) / passed;  // for something that blinks, for example
    this->numbers_changed_ = true;
  }
  this->resting_ = false;
  this->picture_at_ = now;
}

bool Monitor::needs_update(uint32_t now) {
  if (!this->is_on() || now - this->picture_at_ < LIGHT_MS)
    return false;
  if (this->resting_ && (!this->shown_.cpu || now - this->updated_at_ < RESTING_MS))
    return false;
  if (!this->resting_) {
    this->resting_ = this->numbers_changed_ = true;
    this->fps_ = 0;
    this->recent_ = {};
  }
  this->updated_at_ = now;
  return true;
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
    // The time of a task is only counted when another one takes over, so interrupt the other core. That has the priority
    // of this task, which would wait until a picture is sent, see Frame.
    if (core != xPortGetCoreID()) {
      const UBaseType_t priority = uxTaskPriorityGet(nullptr);
      vTaskPrioritySet(nullptr, configMAX_PRIORITIES - 2);
      esp_ipc_call_blocking(core, [](void *) {}, nullptr);
      vTaskPrioritySet(nullptr, priority);
    }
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

/// Side by side when both are shown
Monitor::Chart Monitor::times_chart_() const { return {-CHART_WIDTH / 2, this->shown_.cpu ? 50 : BARS, 3}; }

Monitor::Chart Monitor::cpu_chart_() const {
  const int bars = this->shown_.chart ? 28 : SAMPLES;
  return {CHART_WIDTH / 2 - bars * 2, bars, 2};
}

void Monitor::covered(int y, int &x1, int &x2) const {
  const int middle = this->size_ / 2, down = y - middle;
  x1 = x2 = middle;
  int half = 0;
  if (!this->has_charts_()) {
    half = y >= 8 && y < 26 ? 44 : 0;
  } else if (down >= TOP && down < (this->shown_.chart ? BOTTOM : CPU_BOTTOM)) {
    half = HALF;
  }
  x1 -= half;
  x2 += half;
}

void Monitor::draw(uint16_t *picture, bool swapped, std::vector<Area> &changed) {
  const Target target{picture, this->size_, swapped, changed};
  if (this->restarted_) {
    this->draw_frame_(target);
    const int middle = this->size_ / 2;
    if (this->has_charts_()) {
      target.send(-HALF, TOP, HALF, BOTTOM);
    } else {
      target.send(-44, 8 - middle, 44, 26 - middle);
    }
  }
  if (this->restarted_ || this->numbers_changed_)
    this->draw_numbers_(target);
  this->restarted_ = this->numbers_changed_ = false;
  if (this->shown_.chart) {
    const int bars = this->times_chart_().bars;
    this->drawn_ = std::max<int>(this->drawn_, static_cast<int>(this->count_) - bars);
    while (this->drawn_ != this->count_)
      this->draw_bar_(target, this->drawn_++);
  }
  if (this->shown_.cpu) {
    const int bars = this->cpu_chart_().bars;
    this->samples_drawn_ = std::max<int>(this->samples_drawn_, static_cast<int>(this->samples_) - bars);
    if (this->samples_drawn_ != this->samples_)
      this->draw_cpu_numbers_(target);
    while (this->samples_drawn_ != this->samples_)
      this->draw_sample_(target, this->samples_drawn_++);
  }
}

/// Everything that stays
void Monitor::draw_frame_(const Target &target) const {
  const int middle = this->size_ / 2;
  for (int y = 0; y < this->size_; y++) {
    int x1, x2;
    this->covered(y, x1, x2);
    target.fill(x1 - middle, y - middle, x2 - middle, y - middle + 1, BLACK);
  }
  if (this->shown_.chart) {
    const Chart chart = this->times_chart_();
    target.fill(chart.left, CHART_TOP, chart.right(), CHART_END, DARK);
    static constexpr const char *WORDS[] = {"draw", "send", "wait", "other"};
    static constexpr uint16_t COLORS[] = {DRAW, SEND, WAIT, OTHER};
    for (int i = 0; i < 4; i++)
      target.text(this->table_column_(i), TABLE_ROW, WORDS[i], COLORS[i]);
  }
  if (this->shown_.cpu) {
    const Chart chart = this->cpu_chart_();
    target.fill(chart.left, CHART_TOP, chart.right(), CHART_END, DARK);
    if (this->shown_.chart)
      target.text(CPU_MIDDLE, TOTAL_ROW, "cpu", GREY);
  }
}

int Monitor::times_middle_() const { return this->shown_.chart && this->shown_.cpu ? TIMES_MIDDLE : 0; }

/// The middle of a column
int Monitor::table_column_(int index) const {
  const int width = this->shown_.cpu ? 40 : 48;
  return this->times_middle_() + width * index - width * 3 / 2;
}

static std::string format_ms(uint64_t us) {
  const uint32_t tenths = (us + 50) / 100;
  return tenths < 100 ? std::to_string(tenths / 10) + "." + std::to_string(tenths % 10) : std::to_string((tenths + 5) / 10);
}

void Monitor::draw_numbers_(const Target &target) const {
  const std::string fps = (this->fps_ < 0 ? "-" : std::to_string(this->fps_)) + " fps";
  if (this->has_charts_()) {
    this->draw_table_(target, fps);
    return;
  }
  const int top = 12 - this->size_ / 2;
  target.fill(-42, top - 2, 42, top + CAP + 3, BLACK);
  this->draw_light_(target, -42, top + 1);
  target.text(5, top, fps);
  target.send(-42, top - 2, 42, top + CAP + 3);
}

/// Green while something is drawn, else a grey ring
void Monitor::draw_light_(const Target &target, int x, int y) const {
  static constexpr int INSETS[] = {2, 1, 0, 0, 0, 0, 1, 2}, SIZE = 8;
  for (int row = 0; row < SIZE; row++) {
    const int inset = INSETS[row];
    target.fill(x + inset, y + row, x + SIZE - inset, y + row + 1, this->resting_ ? GREY : LIGHT);
    if (this->resting_ && row > 0 && row < SIZE - 1)
      target.fill(x + inset + 1, y + row, x + SIZE - inset - 1, y + row + 1, BLACK);
  }
}

/// About the pictures in the chart
void Monitor::draw_table_(const Target &target, const std::string &fps) const {
  Movement sum;
  Times longest{};
  uint32_t slow = 0;
  uint64_t pixels = 0;
  for (uint32_t i = this->count_ - std::min<uint32_t>(this->count_, this->times_chart_().bars); i != this->count_; i++) {
    const Bar &bar = this->bars_[i % BARS];
    if (bar.first)
      continue;  // as in the pictures per second
    sum.add(bar.times);
    longest.draw = std::max(longest.draw, bar.times.draw);
    longest.send = std::max(longest.send, bar.times.send);
    longest.wait = std::max(longest.wait, bar.times.wait);
    longest.other = std::max(longest.other, bar.times.other);
    slow += bar.times.busy() > 2 * SCREEN_US + 100;
    pixels += bar.times.pixels;
  }
  const uint32_t count = std::max<uint32_t>(sum.pictures, 1);
  const int middle = this->times_middle_();
  auto row = [&](int x, int half, int y, const std::string &text, bool light = false) {
    target.fill(x - half, y - 2, x + half, y + CAP + 3, BLACK);
    if (light)
      this->draw_light_(target, x - half, y + 1);
    target.text(light ? x + 5 : x, y, text);
    target.send(x - half, y - 2, x + half, y + CAP + 3);
  };
  row(middle, 78, TOTAL_ROW, fps + "   max " + format_ms(sum.longest) + " ms", true);
  if (!this->shown_.chart)
    return;
  const int averages = TABLE_ROW + ROW, half = this->shown_.cpu ? 80 : 96;
  target.fill(middle - half, averages, middle + half, averages + 2 * ROW, BLACK);
  int i = 0;
  for (const auto &[all, most] : {std::pair{sum.draw, longest.draw}, {sum.send, longest.send}, {sum.wait, longest.wait},
                                  {sum.other, longest.other}}) {
    target.text(this->table_column_(i), averages, format_ms(all / count));
    target.text(this->table_column_(i++), averages + ROW, format_ms(most), GREY);
  }
  target.send(middle - half, averages, middle + half, averages + 2 * ROW);
  // The round screen has less space here
  row(this->shown_.cpu ? -20 : 0, 70, SENT_ROW, std::to_string(pixels * 2 / count / 1000) + " KB  slow " +
                                                    std::to_string(slow) + "/" + std::to_string(sum.pictures));
}

/// Below the chart, below each other or side by side
void Monitor::draw_cpu_numbers_(const Target &target) const {
  const int recent = std::min<uint32_t>(this->samples_, 5);  // half a second
  for (int core = 0; core < this->cores_; core++) {
    int sum = 0;
    for (int i = 1; i <= recent; i++)
      sum += this->cpu_[(this->samples_ - i) % SAMPLES][core];
    const int x = this->shown_.chart ? CPU_MIDDLE : this->cores_ == 1 ? 0 : core * 80 - 40;
    const int y = TABLE_ROW + (this->shown_.chart ? core * ROW : 0);
    target.fill(x - 32, y, x + 32, y + CAP + 1, BLACK);
    target.text(x, y, std::to_string(core) + ": " + (recent == 0 ? "-" : std::to_string(sum / recent)) + "%", CPU[core]);
    target.send(x - 32, y, x + 32, y + CAP + 1);
  }
}

/// From the left to the right, and then over the oldest ones
void Monitor::draw_bar_(const Target &target, uint32_t number) const {
  static constexpr int HEIGHT = CHART_END - CHART_TOP;
  const Chart chart = this->times_chart_();
  const Bar &bar = this->bars_[number % BARS];
  const int index = number % chart.bars, x = chart.left + index * chart.width, end = x + chart.width - 1;
  const int right = chart.left + std::min(index + 1 + NEXT, chart.bars) * chart.width;
  target.fill(x, CHART_TOP, right, CHART_END + MARK, BLACK);
  uint32_t sum = 0;
  int from = CHART_END;
  auto part = [&](uint32_t us, uint16_t color) {
    sum += us;
    const int to = CHART_END - std::min<uint64_t>(static_cast<uint64_t>(sum) * HEIGHT / CHART_US, HEIGHT);
    target.fill(x, to, end, from, color);
    from = to;
  };
  part(bar.times.draw, DRAW);
  const uint32_t sending = std::min(bar.times.blocked, bar.times.send);  // the rest was at the same time
  part(sending, SEND);
  part(bar.times.blocked - sending, WAIT);
  part(bar.times.other, OTHER);
  if (sum > CHART_US)  // higher than the chart
    target.fill(x, CHART_TOP, end, CHART_TOP + 2, WHITE);
  if (bar.first)
    target.fill(x, CHART_TOP, x + 1, CHART_END, GREY);
  if (bar.marked)
    target.fill(x, CHART_END + 1, end, CHART_END + MARK, WHITE);
  // 60 and 30 pictures per second
  for (const uint32_t us : {SCREEN_US, 2 * SCREEN_US}) {
    const int y = CHART_END - us * HEIGHT / CHART_US;
    target.fill(x, y, x + 1, y + 1, WHITE);
  }
  target.send(x, CHART_TOP, right, CHART_END + MARK);
}

/// A row for each core
void Monitor::draw_sample_(const Target &target, uint32_t number) const {
  const Chart chart = this->cpu_chart_();
  const int index = number % chart.bars, x = chart.left + index * chart.width;
  const int right = chart.left + std::min(index + 1 + NEXT, chart.bars) * chart.width;
  const int height = (CHART_END - CHART_TOP) / this->cores_;
  target.fill(x, CHART_TOP, right, CHART_END, BLACK);
  for (int core = 0; core < this->cores_; core++) {
    const int end = CHART_TOP + (core + 1) * height - 1;
    target.fill(x, end - this->cpu_[number % SAMPLES][core] * (height - 2) / 100, x + chart.width, end, CPU[core]);
    target.fill(x, end, x + chart.width, end + 1, GREY);
  }
  target.send(x, CHART_TOP, right, CHART_END);
}

}  // namespace esphome::knob_remote
