#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "recorder.h"

namespace esphome::knob_remote {

/// Shows on the device how fast it draws: pictures per second, a chart of the time that each picture took, and how busy
/// the processor is. The charts cover the lower part of the screen, so that the value and most of the ring still show
/// what is operated.
///
/// Showing this must not change what it measures. LVGL still draws and sends everything below, and the pixels here
/// are written into the finished picture. Only the new bar is added each time, so the charts do not move: they start
/// again from the left, like the ones of heart monitors.
///
/// A light says whether something is drawn now, to find a screen that is drawn again without a reason. It only goes
/// off with an update of the monitor itself, which is not counted as a picture.
///
/// With set_redrawing(), the whole screen is drawn again all the time, see KnobRemote::loop(). The pictures per second
/// then say how fast the device is, and not how often something changed.
class Monitor {
 public:
  /// Where the time of one picture went, in µs
  struct Times {
    uint32_t draw, send, wait;  ///< wait: for the screen, see Beam
    uint32_t other;             ///< before drawing: moving the parts, the knob, the web page
    uint32_t idle;              ///< since the picture before, with nothing to draw or too early for the next picture
    uint32_t pixels{0};         ///< that were sent
    bool torn{false};           ///< the screen was reading the rows while they were sent, so it showed two pictures at once
    uint32_t blocked{0};        ///< the next picture could not start, because one was still sent
    /// Until the next picture could start. Without `send` and `wait`, because the other core draws meanwhile.
    uint32_t busy() const { return this->draw + this->blocked + this->other; }
  };
  /// The pictures of one movement, without the first one, which comes after a rest
  struct Movement {
    uint32_t pictures{0}, longest{0};  ///< longest in µs, without idle
    uint64_t draw{0}, send{0}, wait{0}, other{0}, idle{0}, blocked{0};
    uint64_t busy() const { return this->draw + this->blocked + this->other; }
    uint64_t total() const { return this->busy() + this->idle; }
    void add(const Times &times);
  };
  /// Counted for longer than a movement, because it is rare
  struct Tearing {
    uint32_t pictures{0}, torn{0};
  };
  struct Shown {
    bool fps{false}, chart{false}, cpu{false};  ///< the last two only together with the first
  };
  struct Area {
    int x1, y1, x2, y2;  ///< up to, but not including, the last two. All are even, as the screen needs it.
  };

  /// `size` of the screen
  void setup(int size) { this->size_ = size; }
  /// What was below has to be drawn again after this
  void set_shown(const Shown &shown);
  const Shown &shown() const { return this->shown_; }
  /// Whether it is on the screen
  bool is_on() const { return this->shown_.fps; }
  void set_redrawing(bool redrawing) {
    this->redrawing_ = redrawing;
    this->forget();
  }
  bool is_redrawing() const { return this->redrawing_; }
  bool is_measuring() const { return this->is_on() || this->redrawing_ || this->recorder_.is_running(); }
  /// The newest one. A single change of the screen is not a movement.
  const Movement &movement() const { return this->movement_; }
  const Tearing &tearing() const { return this->tearing_; }
  /// Begins again, because pictures are drawn or sent in another way from now on
  void forget();
  Recorder &recorder() { return this->recorder_; }
  const Recorder &recorder() const { return this->recorder_; }

  /// Measures the processor
  void loop(uint32_t now);
  void add(Times times);
  /// The person did something. Marks the next picture.
  void mark() { this->marked_ = true; }

  /// Before draw(), for a picture that LVGL has drawn
  void begin_picture(uint32_t now);
  /// Whether the monitor has something new without a picture: that nothing is drawn any more, or how busy the processor
  /// is meanwhile
  bool needs_update(uint32_t now);
  /// The part of a row that belongs to the monitor, up to, but not including, `x2`. Nothing else may write there.
  void covered(int y, int &x1, int &x2) const;
  /// Adds what has changed. `swapped`: the high byte of each pixel comes first
  void draw(uint16_t *picture, bool swapped, std::vector<Area> &changed);

 protected:
  static constexpr uint32_t MIN_MOVEMENT = 5;  ///< pictures
  static constexpr int CORES = 2, SAMPLES = 108, BARS = 72;

  struct Target;
  struct Chart {
    int left, bars, width;  ///< width of a bar
    int right() const { return this->left + this->bars * this->width; }
  };
  struct Bar {
    Times times;
    bool first, marked;  ///< after a rest, and after the person did something
  };

  bool has_charts_() const { return this->shown_.chart || this->shown_.cpu; }
  Chart times_chart_() const;
  Chart cpu_chart_() const;
  int times_middle_() const;
  int table_column_(int index) const;
  void restart_();
  void draw_frame_(const Target &target) const;
  void draw_numbers_(const Target &target) const;
  void draw_light_(const Target &target, int x, int y) const;
  void draw_table_(const Target &target, const std::string &fps) const;
  void draw_cpu_numbers_(const Target &target) const;
  void draw_bar_(const Target &target, uint32_t number) const;
  void draw_sample_(const Target &target, uint32_t number) const;

  int size_{360};
  Shown shown_;
  bool redrawing_{false};
  Recorder recorder_;

  bool restarted_{true};       ///< nothing is drawn yet
  bool numbers_changed_{false};
  bool resting_{false};        ///< nothing is drawn
  uint32_t picture_at_{0}, updated_at_{0};
  bool marked_{false};
  std::array<Bar, BARS> bars_{};
  uint32_t count_{0}, drawn_{0};  ///< bars
  Movement current_, movement_;
  Tearing tearing_;
  Movement recent_;  ///< since the numbers changed
  int fps_{-1};      ///< on the screen, -1 when it is not known

  /// Percent. ESPHome, and so LVGL, runs on core 1.
  std::array<std::array<uint8_t, CORES>, SAMPLES> cpu_{};
  uint32_t samples_{0}, samples_drawn_{0}, sampled_at_{0};
  std::array<uint32_t, CORES> idle_{};
  uint32_t idle_at_{0};
  int cores_{1};
};

}  // namespace esphome::knob_remote
