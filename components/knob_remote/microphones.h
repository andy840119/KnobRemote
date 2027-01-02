#pragma once

#include <atomic>
#include <cstdint>

#include "esphome/core/defines.h"

#ifdef USE_MICROPHONE
#include "esphome/components/microphone/microphone.h"
#endif

namespace esphome::knob_remote {

/// Measures how loud the two microphones are. Only capture() keeps the sound, for a moment and up to 1 kHz.
/// The microphones only run between start() and stop(). Without them (simulator) it makes up a level.
class Microphones {
 public:
  enum class State : uint8_t { OFF, STARTING, RUNNING, FAILED };
  static constexpr float SILENCE_DB = -90.0f;  ///< the lowest level

#ifdef USE_MICROPHONE
  void set_microphone(microphone::Microphone *microphone) { this->microphone_ = microphone; }
#endif

  void setup();
  void start(uint32_t now);
  void stop();
  /// Returns true when there is something new
  bool loop(uint32_t now);

  State state() const { return this->state_; }
  /// 0 is left, 1 is right. dB below the loudest possible sound, so 0 or less.
  float level(int channel) const { return this->levels_[channel]; }

  static constexpr int CAPTURE_HZ = 2000, CAPTURE_SAMPLES = 800;
  /// Starts to keep the sound of both microphones together. Only while they run.
  void capture() { this->captured_ = 0; }
  bool is_captured() const { return this->captured_ == CAPTURE_SAMPLES; }
  const int32_t *samples() const { return this->samples_; }

 protected:
  static constexpr uint32_t WINDOW_MS = 100;
  static constexpr uint32_t TIMEOUT_MS = 3000;

#ifdef USE_MICROPHONE
  void measure_(const microphone::AudioCapture &capture);  // runs on the task of the microphone
  microphone::Microphone *microphone_{nullptr};
#endif
  State state_{State::OFF};
  uint32_t heard_at_{0};
  float levels_[2]{SILENCE_DB, SILENCE_DB};

  // Only used by the task of the microphone
  int64_t sum_[2]{};
  double energy_[2]{};
  uint32_t frames_{0};
  int64_t capture_sum_{0};
  uint32_t capture_frames_{0};
  // From that task to loop()
  std::atomic<float> measured_[2]{SILENCE_DB, SILENCE_DB};
  std::atomic<bool> fresh_{false};
  int32_t samples_[CAPTURE_SAMPLES]{};
  std::atomic<int> captured_{CAPTURE_SAMPLES};
};

}  // namespace esphome::knob_remote
