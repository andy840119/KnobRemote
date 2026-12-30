#include "sound.h"

#ifdef USE_SPEAKER

#include "esphome/core/log.h"

namespace esphome::knob_remote {

static const char *const TAG = "knob_remote.sound";

void Sound::setup() {
  if (this->amplifier_ != nullptr)
    this->amplifier_->setup();
  this->switch_amplifier_(false);
  this->speaker_->set_volume(CODEC_VOLUME);
}

void Sound::play(int sound, int volume, uint32_t now) {
  this->next_ = sound;
  this->next_volume_ = volume;
  if (this->state_ == State::IDLE || this->state_ == State::FAILED) {
    this->start_(now);
  } else if (this->state_ != State::FINISHING || this->speaker_->is_running()) {
    this->interrupt_(now);
  }
}

void Sound::stop(uint32_t now) {
  this->next_ = NO_SOUND;
  if (this->state_ != State::IDLE && this->state_ != State::FAILED)
    this->interrupt_(now);
}

/// Without what the speaker still has to play
void Sound::interrupt_(uint32_t now) {
  this->switch_amplifier_(false);
  this->speaker_->stop();
  this->progress_at_ = now;
  this->state_ = State::FINISHING;
}

void Sound::start_(uint32_t now) {
  this->synth_.start(this->next_, this->next_volume_);
  this->next_ = NO_SOUND;
  this->speaker_->set_audio_stream_info(audio::AudioStreamInfo(16, CHANNELS, SAMPLE_RATE));
  this->speaker_->start();
  this->chunk_sent_ = sizeof(this->chunk_);
  this->progress_at_ = now;
  this->state_ = State::STARTING;
}

bool Sound::loop(uint32_t now) {
  const State before = this->state_;
  if (before == State::IDLE || before == State::FAILED)
    return false;
  if (before == State::FINISHING && this->speaker_->is_stopped()) {
    this->end_(State::IDLE);
    if (this->next_ != NO_SOUND)
      this->start_(now);
  } else if (now - this->progress_at_ > TIMEOUT_MS) {
    ESP_LOGW(TAG, "The speaker did not %s", before == State::STARTING ? "start" : "finish");
    this->speaker_->stop();
    this->next_ = NO_SOUND;
    this->end_(State::FAILED);
  } else if (before == State::STARTING && this->speaker_->is_running()) {
    this->switch_amplifier_(true);
    this->state_ = State::PLAYING;
  }
  if (this->state_ == State::PLAYING)
    this->write_(now);
  return this->state_ != before;
}

/// Gives the speaker as much as it takes without waiting
void Sound::write_(uint32_t now) {
  while (true) {
    if (this->chunk_sent_ == sizeof(this->chunk_)) {
      if (this->synth_.is_over()) {
        this->speaker_->finish();
        this->state_ = State::FINISHING;
        return;
      }
      for (uint32_t i = 0; i < CHUNK_FRAMES; i++)
        this->chunk_[i * CHANNELS] = this->chunk_[i * CHANNELS + 1] = this->synth_.next();
      this->chunk_sent_ = 0;
    }
    const size_t left = sizeof(this->chunk_) - this->chunk_sent_;
    const size_t sent =
        this->speaker_->play(reinterpret_cast<const uint8_t *>(this->chunk_) + this->chunk_sent_, left, 0);
    this->chunk_sent_ += sent;
    if (sent > 0)
      this->progress_at_ = now;
    if (sent < left)
      return;
  }
}

void Sound::end_(State state) {
  this->switch_amplifier_(false);
  this->state_ = state;
}

void Sound::switch_amplifier_(bool on) {
  if (this->amplifier_ != nullptr)
    this->amplifier_->digital_write(on);
}

}  // namespace esphome::knob_remote

#endif
