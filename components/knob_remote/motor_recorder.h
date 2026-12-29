#pragma once

#include <algorithm>
#include <cstdint>
#include <cstdlib>

#include "microphones.h"
#include "motor.h"

namespace esphome::knob_remote {

/// Listens to a vibration with the microphones, to see how long the motor really moves
class MotorRecorder {
 public:
  enum class State : uint8_t { IDLE, STARTING, RECORDING, DONE, FAILED };

  explicit MotorRecorder(Microphones &microphones) : microphones_(microphones) {}

  State state() const { return this->state_; }
  bool is_running() const { return this->state_ == State::STARTING || this->state_ == State::RECORDING; }

  void start(Motor *motor, uint8_t effect, uint32_t now) {
    this->motor_ = motor;
    this->effect_ = effect;
    this->state_ = State::STARTING;
    this->at_ = now;
    this->microphones_.start(now);
  }
  void stop() {
    if (this->is_running())
      this->end_(State::IDLE);
  }

  /// Returns true when the state has changed
  bool loop(uint32_t now) {
    if (!this->is_running())
      return false;
    this->microphones_.loop(now);
    if (this->state_ == State::STARTING) {
      if (this->microphones_.state() == Microphones::State::FAILED)
        return this->end_(State::FAILED);
      // The microphones need a moment to become quiet after the start
      if (this->microphones_.state() != Microphones::State::RUNNING || now - this->at_ < QUIET_MS)
        return false;
      this->state_ = State::RECORDING;
      this->at_ = now;
      this->microphones_.capture();
      this->motor_->play(this->effect_);
      return true;
    }
    if (this->microphones_.is_captured())
      return this->end_(State::DONE);
    return now - this->at_ > TIMEOUT_MS && this->end_(State::FAILED);
  }

  /// A sample from -100 to 100, where 100 is the loudest one
  int sample(int i) const { return static_cast<int>((this->microphones_.samples()[i] - this->mean_) * 100 / this->peak_); }
  /// The loudest sample, in millionths of the loudest possible one
  int loudness() const { return static_cast<int>(this->peak_ * 1000000 / INT32_MAX); }

 protected:
  static constexpr uint32_t QUIET_MS = 800, TIMEOUT_MS = 1500;

  bool end_(State state) {
    this->state_ = state;
    this->microphones_.stop();
    if (state == State::DONE) {
      const int32_t *samples = this->microphones_.samples();
      int64_t sum = 0;
      for (int i = 0; i < Microphones::CAPTURE_SAMPLES; i++)
        sum += samples[i];
      this->mean_ = sum / Microphones::CAPTURE_SAMPLES;
      this->peak_ = 1;
      for (int i = 0; i < Microphones::CAPTURE_SAMPLES; i++)
        this->peak_ = std::max<int64_t>(this->peak_, std::llabs(samples[i] - this->mean_));
    }
    return true;
  }

  Microphones &microphones_;
  Motor *motor_{nullptr};
  uint8_t effect_{0};
  State state_{State::IDLE};
  uint32_t at_{0};
  int64_t mean_{0}, peak_{1};
};

}  // namespace esphome::knob_remote
