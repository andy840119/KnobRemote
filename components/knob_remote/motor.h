#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>

namespace esphome::knob_remote {

/// Reads and writes the registers of the vibration chip, and tells the time in µs
class MotorBus {
 public:
  virtual bool read(uint8_t reg, uint8_t *value) = 0;
  virtual bool write(uint8_t reg, uint8_t value) = 0;
  virtual uint32_t time() = 0;
  /// Blocks, because the main loop is too slow to end a click of 10 ms in time
  virtual void wait(uint32_t us) = 0;
};

/// Kept when the power is off
struct MotorSettings {
  bool linear{true};  ///< false: a rotating motor (ERM)
  bool calibrated{false};
  uint8_t compensation{0}, back_emf{0}, gain{0};
  uint8_t drive_time{0x13};  ///< from the resonance of a linear motor
  /// 1 to 123, or from Motor::CUSTOM on the vibrations made by the user. Soft bump: the factory firmware of the JC3636F118 uses it for each step.
  uint8_t short_effect{7};
  uint8_t long_effect{14};  ///< strong buzz
};

/// A vibration made by the user instead of one of the effects in the chip
struct Waveform {
  static constexpr int MAX_STEPS = 8;
  static constexpr int MAX_MS = 500;
  /// The chip brakes by itself, or for MANUAL the steps have to: a negative strength pushes the other way
  enum class Brake : uint8_t { OFF, NORMAL, STRONG, MANUAL };
  struct Step {
    int8_t strength;  ///< in %, 0 is a pause. Below 0 only works with MANUAL, or with a rotating motor.
    uint16_t ms;
  };
  char name[32]{};             ///< for the web page
  Brake brake{Brake::NORMAL};  ///< only for a linear motor
  uint8_t count{1};
  Step steps[MAX_STEPS]{{100, 10}};

  bool is_valid() const {
    if (this->brake > Brake::MANUAL || this->count < 1 || this->count > MAX_STEPS)
      return false;
    for (int i = 0; i < this->count; i++) {
      if (this->steps[i].strength < -100 || this->steps[i].strength > 100 || this->steps[i].ms < 1 || this->steps[i].ms > MAX_MS)
        return false;
    }
    return true;
  }
};

/// Kept when the power is off
struct Waveforms {
  static constexpr int MAX = 8;
  uint8_t count{0};
  Waveform list[MAX];

  bool is_valid() const {
    if (this->count > MAX)
      return false;
    for (int i = 0; i < this->count; i++) {
      if (!this->list[i].is_valid())
        return false;
    }
    return true;
  }
};

/// A DRV2605 or DRV2605L with its motor. Plain C++, so that the check can be tested without the chip.
///
/// The chip drives a linear and a rotating motor in different ways, and cannot tell which one it has. check()
/// finds out: a linear motor swings at its own frequency, whatever frequency the chip tries first. The check also
/// calibrates the chip for the motor. It uses the default voltages of the chip, because those of the motor are
/// not known.
class Motor {
 public:
  enum class Result : uint8_t { NONE, LINEAR, ROTATING, UNKNOWN, NO_ANSWER };
  static constexpr int GUESSES = 2;
  static constexpr uint8_t MAX_EFFECT = 123;
  static constexpr uint8_t CUSTOM = 128;  ///< the first of `waveforms`, the others follow

  explicit Motor(MotorBus *bus) : bus_(bus) {}

  MotorSettings settings;
  Waveforms waveforms;

  bool can_play(int effect) const {
    return (effect >= 1 && effect <= MAX_EFFECT) || (effect >= CUSTOM && effect < CUSTOM + this->waveforms.count);
  }
  /// Only the DRV2605L can swing a linear motor at a frequency of our choice, which Waveform::Brake::MANUAL needs
  bool can_push_back() const { return this->has_period_; }
  bool is_ready() const { return this->ready_; }
  bool is_checking() const { return this->step_ != Step::IDLE; }
  Result result() const { return this->result_; }
  /// The frequency in Hz that was measured for each guess, 0 for none
  int measured(int guess) const { return this->measured_[guess]; }

  /// Write the settings to the chip. It can need a moment after a restart, so loop() repeats this.
  bool apply() {
    uint8_t status;
    this->playing_ = false;
    this->has_period_ = false;
    this->ready_ = this->bus_->read(STATUS, &status) && this->use_effects_() && this->use_type_(this->settings.linear) &&
                   this->bus_->write(LIBRARY, this->settings.linear ? 6 : 1);
    this->has_period_ = this->ready_ && (status >> 5) == DRV2605L;
    if (this->ready_ && this->settings.linear)
      this->ready_ = this->change_(CONTROL1, 0x1F, this->settings.drive_time);
    if (this->ready_ && this->settings.calibrated) {
      this->ready_ = this->bus_->write(COMPENSATION, this->settings.compensation) &&
                     this->bus_->write(BACK_EMF, this->settings.back_emf) &&
                     this->change_(FEEDBACK, 0x03, this->settings.gain);
    } else if (this->ready_) {
      this->ready_ = this->bus_->write(COMPENSATION, 0x0C) && this->bus_->write(BACK_EMF, 0x6C) &&
                     this->change_(FEEDBACK, 0x03, 2);  // as after a reset of the chip
    }
    return this->ready_;
  }

  /// Use another kind of motor than the check found. The calibration belongs to the kind.
  void set_linear(bool linear) {
    if (linear != this->settings.linear) {
      this->settings.linear = linear;
      this->settings.calibrated = false;
      this->settings.drive_time = 0x13;
    }
    this->apply();
  }

  void play(uint8_t effect) {
    if (!this->ready_ || this->is_checking() || !this->can_play(effect))
      return;
    if (effect >= CUSTOM) {
      this->waveform_ = this->waveforms.list[effect - CUSTOM];
      this->play_waveform_();
      return;
    }
    if (this->playing_)
      this->end_waveform_();
    // The chip ignores a start while it still plays, so stop first
    this->bus_->write(GO, 0) && this->bus_->write(SEQUENCE, effect) && this->bus_->write(SEQUENCE + 1, 0) &&
        this->bus_->write(GO, 1);
  }

  /// Takes about 4 seconds, during which the motor buzzes. Call loop() meanwhile.
  void check(uint32_t now) {
    if (this->is_checking())
      return;
    this->result_ = Result::NONE;
    this->measured_[0] = this->measured_[1] = 0;
    this->guess_ = 0;
    if (!this->apply()) {
      this->result_ = Result::NO_ANSWER;
      return;
    }
    this->calibrate_(Step::GUESS, true, drive_time_for(GUESS_HZ[0]), now);
  }

  /// Returns true when a check has just ended
  bool loop(uint32_t now) {
    if (this->playing_)
      this->loop_waveform_();
    if (this->step_ == Step::IDLE) {
      if (!this->ready_ && this->tries_ < 20 && now - this->at_ >= 500) {
        this->at_ = now;
        this->tries_++;
        this->apply();
      }
      return false;
    }
    if (this->step_ == Step::BUZZ) {
      this->measure_(now);
    } else {
      this->wait_for_calibration_(now);
    }
    return this->step_ == Step::IDLE;
  }

  static uint8_t drive_time_for(int hz) {
    const float value = (500.0f / hz - 0.5f) / 0.1f;  // half a swing
    return value < 0 ? 0 : value > 31 ? 31 : static_cast<uint8_t>(std::lround(value));
  }

 protected:
  enum Register : uint8_t {
    STATUS = 0x00,
    MODE = 0x01,
    LEVEL = 0x02,
    LIBRARY = 0x03,
    SEQUENCE = 0x04,
    GO = 0x0C,
    COMPENSATION = 0x18,
    BACK_EMF = 0x19,
    FEEDBACK = 0x1A,
    CONTROL1 = 0x1B,
    CONTROL2 = 0x1C,
    CONTROL3 = 0x1D,
    CONTROL4 = 0x1E,
    OPEN_LOOP_PERIOD = 0x20,
    PERIOD = 0x22,
  };
  static constexpr uint8_t MODE_LEVEL = 5, MODE_CALIBRATE = 7, FAILED = 0x08;
  static constexpr int GUESS_HZ[GUESSES] = {150, 240};
  static constexpr int SAMPLES = 8;
  static constexpr uint8_t BIDIRECTIONAL = 0x80, BRAKE_MASK = 0x70;
  static constexpr uint8_t BRAKES[] = {0x70, 0x30, 0x50, 0x70};  // as Waveform::Brake: off, 4x as after a reset, 8x
  static constexpr uint8_t DRV2605L = 7;            // in STATUS
  static constexpr uint8_t OPEN_LOOP = 0x05;        // for a linear motor, and change the level twice per swing
  static constexpr float PERIOD_US = 98.46f;
  static constexpr int MAX_WAIT_US = 20000;

  enum class Step : uint8_t { IDLE, GUESS, BUZZ, FINAL, ROTATING };

  bool change_(uint8_t reg, uint8_t mask, uint8_t value) {
    uint8_t old;
    return this->bus_->read(reg, &old) && this->bus_->write(reg, (old & ~mask) | (value & mask));
  }
  bool use_type_(bool linear) {
    // Linear: the chip follows the swing of the motor. Rotating: its effects are made for a fixed voltage.
    return this->change_(FEEDBACK, 0x80, linear ? 0x80 : 0) && this->change_(CONTROL3, 0x29, linear ? 0x08 : 0x28);
  }

  /// Drive a linear motor at its own frequency, without the feedback of the chip. LEVEL then goes from -100 % at 0
  /// over nothing at 0x80 to 100 %. Below 0x80 it swings the other way round, which stops a motor that still swings.
  bool use_open_loop_() {
    const int half_us = 500 + 100 * this->settings.drive_time;
    return this->use_level_(false) &&
           this->bus_->write(OPEN_LOOP_PERIOD, static_cast<uint8_t>(std::lround(2 * half_us / PERIOD_US))) &&
           this->change_(CONTROL3, OPEN_LOOP, OPEN_LOOP);
  }
  /// Prepares the chip to drive the motor at LEVEL, once MODE is MODE_LEVEL. In the bidirectional mode, which the effects need, a linear motor gets nothing
  /// below 0x80, so use the other mode: from 0 to 0xFF. The chip then brakes by itself when the level falls.
  bool use_level_(bool linear) {
    return this->bus_->write(GO, 0) && this->bus_->write(LEVEL, linear ? 0 : 0x80) &&
           this->change_(CONTROL2, BIDIRECTIONAL, linear ? 0 : BIDIRECTIONAL);
  }
  bool use_effects_() {
    return this->bus_->write(MODE, 0) && this->bus_->write(LEVEL, 0) &&
           this->change_(CONTROL2, BIDIRECTIONAL, BIDIRECTIONAL) &&
           this->change_(CONTROL3, OPEN_LOOP, 0) &&
           this->change_(FEEDBACK, BRAKE_MASK, BRAKES[static_cast<int>(Waveform::Brake::NORMAL)]);
  }

  void play_waveform_() {
    this->both_ways_ = !this->settings.linear;
    if (this->settings.linear && this->waveform_.brake == Waveform::Brake::MANUAL) {
      if (this->can_push_back()) {
        this->both_ways_ = true;
      } else {
        this->waveform_.brake = Waveform::Brake::NORMAL;
      }
    }
    const bool open_loop = this->both_ways_ && this->settings.linear;
    this->playing_ = (open_loop ? this->use_open_loop_() : this->use_level_(this->settings.linear)) &&
                     this->change_(FEEDBACK, BRAKE_MASK, BRAKES[static_cast<int>(this->waveform_.brake)]);
    if (!this->playing_) {
      this->apply();
      return;
    }
    this->index_ = 0;
    this->pushing_ = false;
    this->write_step_();
    this->loop_waveform_();
  }

  /// Pushes as the current step says, or stops the motor for a pause and after the last step
  void write_step_() {
    const int strength = this->index_ < this->waveform_.count ? this->waveform_.steps[this->index_].strength : 0;
    const int level = this->both_ways_ ? 0x80 + strength * 127 / 100 : std::max(strength, 0) * 255 / 100;
    this->step_at_ = this->bus_->time();
    if (strength > 0 || (strength < 0 && this->both_ways_)) {
      this->bus_->write(LEVEL, level);
      if (!this->pushing_)
        this->bus_->write(MODE, MODE_LEVEL);
      this->pushing_ = true;
      this->push_us_ = this->waveform_.steps[this->index_].ms * 1000;
      return;
    }
    if (!this->pushing_)
      return;
    // The chip does not become quiet by itself: at level 0 the motor went on shaking until the mode changed, more than
    // 100 ms on a JC3636F318. So let the chip brake at most as long as it pushed, and then turn its output off.
    if (!this->both_ways_ && this->waveform_.brake != Waveform::Brake::OFF) {
      this->bus_->write(LEVEL, 0);
      this->bus_->wait(std::min(this->push_us_, MAX_WAIT_US));
    }
    this->bus_->write(MODE, 0);
    this->pushing_ = false;
  }

  /// Waits for the end of a step when it is near. Longer steps let the main loop go on.
  void loop_waveform_() {
    int waited = 0;
    while (this->index_ < this->waveform_.count) {
      const int left =
          this->waveform_.steps[this->index_].ms * 1000 - static_cast<int>(this->bus_->time() - this->step_at_);
      if (left > 0) {
        // A push has to end in time, but a pause can become a little longer
        if (left + (this->pushing_ ? 0 : waited) > MAX_WAIT_US)
          return;
        this->bus_->wait(left);
        waited += left;
      }
      this->index_++;
      this->write_step_();
    }
    this->end_waveform_();
  }

  void end_waveform_() {
    this->playing_ = false;
    this->use_effects_();
  }

  void calibrate_(Step step, bool linear, uint8_t drive_time, uint32_t now) {
    this->step_ = step;
    this->at_ = now;
    const bool ok = this->bus_->write(GO, 0) && this->use_type_(linear) &&
                    this->change_(CONTROL1, 0x1F, linear ? drive_time : 0x13) &&
                    this->change_(CONTROL4, 0x30, 0x30) &&  // the longest calibration, about 1 s
                    this->bus_->write(MODE, MODE_CALIBRATE) && this->bus_->write(GO, 1);
    if (!ok)
      this->finish_(Result::NO_ANSWER);
  }

  void wait_for_calibration_(uint32_t now) {
    if (now - this->at_ < 100)
      return;
    uint8_t go = 1, status = FAILED;
    const bool ended = this->bus_->read(GO, &go) && (go & 1) == 0;
    if (!ended && now - this->at_ < 2500)
      return;
    const bool ok = ended && this->bus_->read(STATUS, &status) && (status & FAILED) == 0;
    if (this->step_ == Step::GUESS) {
      // Also measure after a failed calibration: the frequency says more
      this->calibration_ok_[this->guess_] = ok;
      this->step_ = Step::BUZZ;
      this->at_ = now;
      this->samples_ = 0;
      this->sum_ = this->low_ = this->high_ = 0;
      if (!this->use_level_(true) || !this->bus_->write(LEVEL, 0x80) || !this->bus_->write(MODE, MODE_LEVEL))
        this->finish_(Result::NO_ANSWER);
      return;
    }
    if (!ok) {
      this->finish_(this->step_ == Step::FINAL ? Result::LINEAR : Result::UNKNOWN);
      return;
    }
    MotorSettings found = this->settings;
    found.linear = this->step_ == Step::FINAL;
    found.calibrated = true;
    uint8_t gain = 0;
    if (!this->bus_->read(COMPENSATION, &found.compensation) || !this->bus_->read(BACK_EMF, &found.back_emf) ||
        !this->bus_->read(FEEDBACK, &gain)) {
      this->finish_(Result::NO_ANSWER);
      return;
    }
    found.gain = gain & 0x03;
    found.drive_time = found.linear ? drive_time_for(this->frequency_()) : 0x13;
    this->settings = found;
    this->finish_(found.linear ? Result::LINEAR : Result::ROTATING);
  }

  void measure_(uint32_t now) {
    // The first moment is needed to start swinging
    if (now - this->at_ < 300u + 25u * this->samples_)
      return;
    uint8_t period = 0;
    if (!this->bus_->read(PERIOD, &period)) {
      this->finish_(Result::NO_ANSWER);
      return;
    }
    this->sum_ += period;
    this->low_ = this->samples_ == 0 || period < this->low_ ? period : this->low_;
    this->high_ = period > this->high_ ? period : this->high_;
    if (++this->samples_ < SAMPLES)
      return;
    this->use_effects_();
    const bool steady = this->low_ > 0 && this->high_ - this->low_ <= 3;
    this->measured_[this->guess_] = steady ? std::lround(1e6f * SAMPLES / (this->sum_ * 98.46f)) : 0;
    if (++this->guess_ < GUESSES) {
      this->calibrate_(Step::GUESS, true, drive_time_for(GUESS_HZ[this->guess_]), now);
    } else if (this->is_linear_()) {
      this->calibrate_(Step::FINAL, true, drive_time_for(this->frequency_()), now);
    } else {
      this->calibrate_(Step::ROTATING, false, 0, now);
    }
  }

  int frequency_() const { return (this->measured_[0] + this->measured_[1]) / 2; }
  bool is_linear_() const {
    const int a = this->measured_[0], b = this->measured_[1];
    return (this->calibration_ok_[0] || this->calibration_ok_[1]) && a >= 80 && b >= 80 && a <= 400 && b <= 400 &&
           std::abs(a - b) * 100 <= 8 * this->frequency_();
  }

  void finish_(Result result) {
    if (result == Result::LINEAR && !this->settings.linear) {
      // The type is clear, but the last calibration failed
      this->settings.linear = true;
      this->settings.calibrated = false;
      this->settings.drive_time = drive_time_for(this->frequency_());
    }
    this->result_ = result;
    this->step_ = Step::IDLE;
    this->bus_->write(GO, 0);
    this->bus_->write(LEVEL, 0);
    this->apply();
  }

  MotorBus *bus_;
  bool ready_{false};
  int tries_{0};
  Step step_{Step::IDLE};
  uint32_t at_{0};
  Result result_{Result::NONE};
  int guess_{0};
  bool calibration_ok_[GUESSES]{};
  int measured_[GUESSES]{};
  int samples_{0}, sum_{0}, low_{0}, high_{0};
  // The custom vibration
  Waveform waveform_;  ///< a copy, because the list can change meanwhile
  bool has_period_{false};
  bool playing_{false};
  bool both_ways_{false};  ///< LEVEL can be negative
  bool pushing_{false};
  int push_us_{0};  ///< the length of the last push
  int index_{0};    ///< the current step
  uint32_t step_at_{0};
};

}  // namespace esphome::knob_remote
