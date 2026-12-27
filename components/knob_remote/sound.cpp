#include "sound.h"

#ifdef USE_SPEAKER

#include <cmath>

#include "esphome/core/log.h"

namespace esphome::knob_remote {

static const char *const TAG = "knob_remote.sound";

struct Note {
  float hz;  // 0: silence
  uint32_t ms;
};
// The silence gives the codec and the amplifier time to start and to fade out
static constexpr Note CHIME[] = {{0, 100}, {880.0f, 180}, {1318.5f, 420}, {0, 50}};

static constexpr float AMPLITUDE = 0.5f * 32767;
static constexpr float FADE_IN_S = 0.005f;
static constexpr float TWO_PI = 6.2831853f;

void Sound::setup() {
  if (this->amplifier_ != nullptr)
    this->amplifier_->setup();
  this->switch_amplifier_(false);
  this->speaker_->set_volume(VOLUME);
}

void Sound::play(uint32_t now) {
  if (this->state_ != State::IDLE && this->state_ != State::FAILED)
    return;
  this->speaker_->set_audio_stream_info(audio::AudioStreamInfo(16, CHANNELS, SAMPLE_RATE));
  this->speaker_->start();
  this->frame_ = 0;
  this->chunk_sent_ = sizeof(this->chunk_);
  this->started_at_ = now;
  this->state_ = State::STARTING;
}

bool Sound::loop(uint32_t now) {
  const State before = this->state_;
  if (before == State::IDLE || before == State::FAILED)
    return false;
  if (before == State::FINISHING && this->speaker_->is_stopped()) {
    this->stop_(State::IDLE);
  } else if (now - this->started_at_ > TIMEOUT_MS) {
    ESP_LOGW(TAG, "The speaker did not %s", before == State::STARTING ? "start" : "finish");
    this->speaker_->stop();
    this->stop_(State::FAILED);
  } else if (before == State::STARTING && this->speaker_->is_running()) {
    this->switch_amplifier_(true);
    this->state_ = State::PLAYING;
  }
  if (this->state_ == State::PLAYING)
    this->write_();
  return this->state_ != before;
}

/// Gives the speaker as much as it takes without waiting
void Sound::write_() {
  static constexpr uint32_t FRAMES = [] {
    uint32_t ms = 0;
    for (const Note &note : CHIME)
      ms += note.ms;
    return ms * (SAMPLE_RATE / 1000);
  }();
  while (true) {
    if (this->chunk_sent_ == sizeof(this->chunk_)) {
      if (this->frame_ >= FRAMES) {
        this->speaker_->finish();
        this->state_ = State::FINISHING;
        return;
      }
      this->fill_chunk_();
      this->chunk_sent_ = 0;
    }
    const size_t left = sizeof(this->chunk_) - this->chunk_sent_;
    const size_t sent =
        this->speaker_->play(reinterpret_cast<const uint8_t *>(this->chunk_) + this->chunk_sent_, left, 0);
    this->chunk_sent_ += sent;
    if (sent < left)
      return;
  }
}

void Sound::fill_chunk_() {
  for (uint32_t i = 0; i < CHUNK_FRAMES; i++, this->frame_++) {
    uint32_t start = 0;
    float value = 0;
    for (const Note &note : CHIME) {
      const uint32_t frames = note.ms * (SAMPLE_RATE / 1000);
      if (this->frame_ < start + frames) {
        // Fades in and out, because a sudden start or end clicks
        const float t = static_cast<float>(this->frame_ - start) / SAMPLE_RATE;
        const float rest = 1.0f - static_cast<float>(this->frame_ - start) / frames;
        value = std::sin(TWO_PI * note.hz * t) * std::fmin(1.0f, t / FADE_IN_S) * rest * rest;
        break;
      }
      start += frames;
    }
    const auto sample = static_cast<int16_t>(AMPLITUDE * value);
    this->chunk_[i * CHANNELS] = this->chunk_[i * CHANNELS + 1] = sample;
  }
}

void Sound::stop_(State state) {
  this->switch_amplifier_(false);
  this->state_ = state;
}

void Sound::switch_amplifier_(bool on) {
  if (this->amplifier_ != nullptr)
    this->amplifier_->digital_write(on);
}

}  // namespace esphome::knob_remote

#endif
