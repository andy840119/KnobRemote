#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iterator>

namespace esphome::knob_remote {

// The sounds of the device. They are calculated, so they need no memory and no files, and nobody else has rights to
// them. Plain C++: nothing here depends on the speaker.

struct Note {
  uint16_t hz;  ///< 0: silence
  uint16_t ms;
};
struct SoundInfo {
  static constexpr int MAX_NOTES = 14;
  const char *id;
  Note notes[MAX_NOTES];  ///< up to one without a length
};

inline constexpr int NO_SOUND = -1;
/// A small speaker is loudest between about 800 and 3000 Hz
inline constexpr SoundInfo SOUNDS[] = {
    {"chime", {{880, 180}, {1319, 420}}},
};

/// Its place in SOUNDS, or NO_SOUND
inline int find_sound(const char *id) {
  for (size_t i = 0; i < std::size(SOUNDS); i++) {
    if (std::strcmp(SOUNDS[i].id, id) == 0)
      return i;
  }
  return NO_SOUND;
}

/// Calculates a sound, one number after the other
class Synth {
 public:
  static constexpr uint32_t SAMPLE_RATE = 48000;
  /// The silence gives the codec and the amplifier time to start and to fade out
  static constexpr uint32_t BEFORE_MS = 100, AFTER_MS = 50;

  Synth() {
    for (size_t i = 0; i < this->sine_.size(); i++)
      this->sine_[i] = std::sin(6.2831853f * i / this->sine_.size());
  }

  /// volume: %
  void start(int sound, int volume) {
    this->sound_ = &SOUNDS[sound];
    // The ear hears half of the loudness at far less than half of the amplitude
    const float part = volume / 100.0f;
    this->amplitude_ = LOUDEST * part * part;
    this->note_ = -1;
    this->frame_ = 0;
    this->frames_ = BEFORE_MS * (SAMPLE_RATE / 1000);
    this->ends_ = this->is_over_ = false;
  }
  bool is_over() const { return this->is_over_; }

  int16_t next() {
    if (this->frame_ == this->frames_)
      this->next_note_();
    if (this->is_over_)
      return 0;
    const uint32_t frame = this->frame_++;
    const Note *note = this->note_of_();
    if (note == nullptr || note->hz == 0)
      return 0;
    // Fades in and out, because a sudden start or end clicks
    const float rest = 1 - static_cast<float>(frame) / this->frames_;
    const float start = std::min(1.0f, frame / FADE_FRAMES), end = std::min(1.0f, (this->frames_ - frame) / FADE_FRAMES);
    const float value = 0.9f * this->wave_(1) * rest * rest + 0.1f * this->wave_(2) * rest * rest * rest * rest;
    return static_cast<int16_t>(this->amplitude_ * value * start * end);
  }

 protected:
  static constexpr float LOUDEST = 0.9f * 32767;
  static constexpr float FADE_FRAMES = 0.005f * SAMPLE_RATE;

  const Note *note_of_() const {
    return this->note_ >= 0 && this->note_ < SoundInfo::MAX_NOTES && this->sound_->notes[this->note_].ms != 0
               ? &this->sound_->notes[this->note_]
               : nullptr;
  }
  void next_note_() {
    if (this->ends_) {
      this->ends_ = false;
      this->is_over_ = true;
      return;
    }
    this->note_++;
    this->frame_ = 0;
    const Note *note = this->note_of_();
    this->ends_ = note == nullptr;
    this->frames_ = (this->ends_ ? AFTER_MS : note->ms) * (SAMPLE_RATE / 1000);
  }
  float wave_(float times) const {
    const float turns = this->sound_->notes[this->note_].hz * times / SAMPLE_RATE * this->frame_;
    return this->sine_[static_cast<uint32_t>(turns * this->sine_.size()) % this->sine_.size()];
  }

  std::array<float, 1024> sine_;
  const SoundInfo *sound_{SOUNDS};
  float amplitude_{0};
  int note_{-1};  ///< -1: the silence before the first one
  uint32_t frame_{0}, frames_{0};  ///< of the note
  bool ends_{false}, is_over_{true};
};

}  // namespace esphome::knob_remote
