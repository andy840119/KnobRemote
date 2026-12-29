#pragma once

#include <cstdint>

#include "esphome/core/helpers.h"

namespace esphome::knob_remote {

/// Records for a while how fast the device draws, to look at it later: every picture, how busy the processor is, and
/// what the person does. It is written as JSON into PSRAM at once, so that nothing has to be prepared or sent before
/// the end.
///
/// "rows" is a list in the order of time. Each row starts with its kind, and "columns" says what follows for the
/// kinds "picture", "cpu" and "touch". All others are what the device received or shows: time, detail, value.
class Recorder {
 public:
  static constexpr int MAX_SECONDS = 30;
  enum class State : uint8_t { NONE, RUNNING, DONE, FAILED };

  /// `refresh_us` is the time between two pictures of the screen, or 0 when it is not known
  void start(int seconds, uint32_t refresh_us, bool internal_draw_buffer);
  void stop();
  /// True when it has just ended
  bool loop();
  State state() const { return this->state_; }
  bool is_running() const { return this->state_ == State::RUNNING; }

  /// Nothing happens while it is not running. Times in µs.
  void add_picture(uint32_t draw, uint32_t send, uint32_t wait, uint32_t other, uint32_t pixels, uint32_t idle,
                   uint32_t blocked);
  void add_cpu(int core_0, int core_1);  ///< percent, -1 without this core
  void add_touch(int x, int y);             ///< for every report of the touchscreen
  /// The texts are not escaped
  void add_event(const char *kind, const char *detail, int value);

  /// JSON, only when it is done
  const uint8_t *data() const { return this->state_ == State::DONE ? this->text_ : nullptr; }
  size_t size() const { return this->state_ == State::DONE ? this->size_ : 0; }

 protected:
  /// A picture takes up to 65 characters and a touch 25, and there are about 60 of each in a second
  static constexpr size_t CAPACITY = 224 * 1024;
  static constexpr size_t MAX_ROW = 200;

  uint32_t passed_() const;
  void write_(const char *format, ...) __attribute__((format(printf, 2, 3)));

  uint8_t *text_{nullptr};
  size_t size_{0};
  uint32_t start_{0}, length_{0};  // µs
  State state_{State::NONE};
};

}  // namespace esphome::knob_remote
