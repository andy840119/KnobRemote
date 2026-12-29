#include "microphones.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace esphome::knob_remote {

void Microphones::setup() {
#ifdef USE_MICROPHONE
  if (this->microphone_ != nullptr)
    this->microphone_->add_data_callback([this](const microphone::AudioCapture &capture) { this->measure_(capture); });
#endif
}

void Microphones::start(uint32_t now) {
  this->levels_[0] = this->levels_[1] = SILENCE_DB;
  this->fresh_ = false;
  this->heard_at_ = now;
  this->state_ = State::STARTING;
#ifdef USE_MICROPHONE
  if (this->microphone_ != nullptr)
    this->microphone_->start();
#endif
}

void Microphones::stop() {
  if (this->state_ == State::OFF)
    return;
  this->state_ = State::OFF;
#ifdef USE_MICROPHONE
  if (this->microphone_ != nullptr)
    this->microphone_->stop();
#endif
}

bool Microphones::loop(uint32_t now) {
  if (this->state_ == State::OFF)
    return false;
#ifdef USE_HOST
  if (now - this->heard_at_ >= WINDOW_MS) {
    this->measured_[0] = -45.0f + 25.0f * std::sin(now / 700.0f);
    this->measured_[1] = -45.0f + 25.0f * std::sin(now / 900.0f);
    this->fresh_ = true;
  }
#endif
  if (this->fresh_.exchange(false)) {
    this->levels_[0] = this->measured_[0];
    this->levels_[1] = this->measured_[1];
    this->heard_at_ = now;
    this->state_ = State::RUNNING;
    return true;
  }
  if (this->state_ != State::FAILED && now - this->heard_at_ > TIMEOUT_MS) {
    this->state_ = State::FAILED;
    return true;
  }
  return false;
}

#ifdef USE_MICROPHONE
void Microphones::measure_(const microphone::AudioCapture &capture) {
  const uint32_t bytes = capture.stream_info.get_bits_per_sample() / 8;
  const uint32_t channels = capture.stream_info.get_channels();
  if ((bytes != 2 && bytes != 4) || channels == 0)
    return;
  const uint32_t window = capture.stream_info.get_sample_rate() * WINDOW_MS / 1000;
  const uint8_t *data = capture.data.data();
  const uint32_t frames_per_sample = std::max<uint32_t>(1, capture.stream_info.get_sample_rate() / CAPTURE_HZ);
  for (size_t left = capture.data.size() / (bytes * channels); left > 0; left--, data += bytes * channels) {
    int64_t both = 0;
    for (uint32_t channel = 0; channel < 2; channel++) {
      // The highest 16 or 32 bits of the sample, as a 32 bit number. One microphone counts for both sides.
      int32_t value = 0;
      memcpy(reinterpret_cast<uint8_t *>(&value) + 4 - bytes, data + bytes * std::min(channel, channels - 1), bytes);
      both += value;
      this->sum_[channel] += value;
      this->energy_[channel] += static_cast<double>(value) * value;
    }
    this->capture_sum_ += both / 2;
    if (++this->capture_frames_ >= frames_per_sample) {
      const int at = this->captured_;
      if (at < CAPTURE_SAMPLES) {
        this->samples_[at] = static_cast<int32_t>(this->capture_sum_ / this->capture_frames_);
        this->captured_ = at + 1;
      }
      this->capture_sum_ = 0;
      this->capture_frames_ = 0;
    }
    if (++this->frames_ < window)
      continue;
    for (int channel = 0; channel < 2; channel++) {
      // Without the constant part, which is not sound
      const double mean = static_cast<double>(this->sum_[channel]) / this->frames_;
      const double power = std::max(0.0, this->energy_[channel] / this->frames_ - mean * mean);
      const auto level = static_cast<float>(10.0 * std::log10(power / (2147483648.0 * 2147483648.0) + 1e-12));
      this->measured_[channel] = std::clamp(level, SILENCE_DB, 0.0f);
      this->sum_[channel] = 0;
      this->energy_[channel] = 0;
    }
    this->frames_ = 0;
    this->fresh_ = true;
  }
}
#endif

}  // namespace esphome::knob_remote
