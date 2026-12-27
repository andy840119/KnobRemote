#pragma once

#include "esphome/core/defines.h"

#ifdef USE_SPEAKER

#include <cstdint>

#include "esphome/components/speaker/speaker.h"
#include "esphome/core/gpio.h"

namespace esphome::knob_remote {

/// Plays a short chime on the speaker. The amplifier is only on while it plays, because it can hiss and uses power.
class Sound {
 public:
  enum class State : uint8_t { IDLE, STARTING, PLAYING, FINISHING, FAILED };

  explicit Sound(speaker::Speaker *speaker) : speaker_(speaker) {}
  /// Switches the amplifier of the speaker, optional
  void set_amplifier(GPIOPin *pin) { this->amplifier_ = pin; }

  void setup();
  void play(uint32_t now);
  /// Returns true when the state changed
  bool loop(uint32_t now);
  State state() const { return this->state_; }

 protected:
  static constexpr uint32_t SAMPLE_RATE = 48000;
  static constexpr uint32_t CHANNELS = 2;
  static constexpr uint32_t CHUNK_FRAMES = 480;  // 10 ms
  static constexpr uint32_t TIMEOUT_MS = 3000;
  static constexpr float VOLUME = 0.8f;

  void write_();
  void fill_chunk_();
  void stop_(State state);
  void switch_amplifier_(bool on);

  speaker::Speaker *speaker_;
  GPIOPin *amplifier_{nullptr};
  State state_{State::IDLE};
  uint32_t started_at_{0};
  uint32_t frame_{0};  // the next one to calculate
  int16_t chunk_[CHUNK_FRAMES * CHANNELS];
  size_t chunk_sent_{sizeof(chunk_)};  // bytes. The speaker can take a part of a chunk
};

}  // namespace esphome::knob_remote

#endif
