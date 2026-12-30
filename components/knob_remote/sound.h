#pragma once

#include "esphome/core/defines.h"

#ifdef USE_SPEAKER

#include <cstdint>

#include "sounds.h"

#include "esphome/components/speaker/speaker.h"
#include "esphome/core/gpio.h"

namespace esphome::knob_remote {

/// Plays one of SOUNDS on the speaker. The amplifier is only on while it plays, because it can hiss and uses power.
class Sound {
 public:
  enum class State : uint8_t { IDLE, STARTING, PLAYING, FINISHING, FAILED };

  explicit Sound(speaker::Speaker *speaker) : speaker_(speaker) {}
  /// Switches the amplifier of the speaker, optional
  void set_amplifier(GPIOPin *pin) { this->amplifier_ = pin; }

  void setup();
  /// From its start. One that plays is stopped first. volume: %
  void play(int sound, int volume, uint32_t now);
  /// At once
  void stop(uint32_t now);
  /// Returns true when the state changed
  bool loop(uint32_t now);
  State state() const { return this->state_; }

 protected:
  static constexpr uint32_t SAMPLE_RATE = Synth::SAMPLE_RATE;
  static constexpr uint32_t CHANNELS = 2;
  static constexpr uint32_t CHUNK_FRAMES = 480;  // 10 ms
  static constexpr uint32_t TIMEOUT_MS = 3000;  ///< without any progress
  static constexpr float CODEC_VOLUME = 0.9f;  ///< the loudness is part of the sound

  void start_(uint32_t now);
  void interrupt_(uint32_t now);
  void write_(uint32_t now);
  void fill_chunk_();
  void end_(State state);
  void switch_amplifier_(bool on);

  speaker::Speaker *speaker_;
  GPIOPin *amplifier_{nullptr};
  State state_{State::IDLE};
  uint32_t progress_at_{0};
  Synth synth_;
  int next_{NO_SOUND}, next_volume_{0};  // when the speaker has stopped
  int16_t chunk_[CHUNK_FRAMES * CHANNELS];
  size_t chunk_sent_{sizeof(chunk_)};  // bytes. The speaker can take a part of a chunk
};

}  // namespace esphome::knob_remote

#endif
