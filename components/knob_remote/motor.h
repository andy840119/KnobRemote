#pragma once

#include <cmath>
#include <cstdint>
#include <cstdlib>

namespace esphome::knob_remote {

/// Reads and writes the registers of the vibration chip
class MotorBus {
 public:
  virtual bool read(uint8_t reg, uint8_t *value) = 0;
  virtual bool write(uint8_t reg, uint8_t value) = 0;
};

/// Kept when the power is off
struct MotorSettings {
  bool linear{true};  ///< false: a rotating motor (ERM)
  bool calibrated{false};
  uint8_t compensation{0}, back_emf{0}, gain{0};
  uint8_t drive_time{0x13};  ///< from the resonance of a linear motor
  uint8_t short_effect{7};   ///< soft bump: the factory firmware of the JC3636F118 uses it for each step
  uint8_t long_effect{14};   ///< strong buzz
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

  explicit Motor(MotorBus *bus) : bus_(bus) {}

  MotorSettings settings;

  bool is_ready() const { return this->ready_; }
  bool is_checking() const { return this->step_ != Step::IDLE; }
  Result result() const { return this->result_; }
  /// The frequency in Hz that was measured for each guess, 0 for none
  int measured(int guess) const { return this->measured_[guess]; }

  /// Write the settings to the chip. It can need a moment after a restart, so loop() repeats this.
  bool apply() {
    uint8_t status;
    this->ready_ = this->bus_->read(STATUS, &status) && this->bus_->write(MODE, 0) && this->use_type_(this->settings.linear) &&
                   this->bus_->write(LIBRARY, this->settings.linear ? 6 : 1);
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
    if (!this->ready_ || this->is_checking() || effect < 1 || effect > MAX_EFFECT)
      return;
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
    CONTROL3 = 0x1D,
    CONTROL4 = 0x1E,
    PERIOD = 0x22,
  };
  static constexpr uint8_t MODE_LEVEL = 5, MODE_CALIBRATE = 7, FAILED = 0x08;
  static constexpr int GUESS_HZ[GUESSES] = {150, 240};
  static constexpr int SAMPLES = 8;

  enum class Step : uint8_t { IDLE, GUESS, BUZZ, FINAL, ROTATING };

  bool change_(uint8_t reg, uint8_t mask, uint8_t value) {
    uint8_t old;
    return this->bus_->read(reg, &old) && this->bus_->write(reg, (old & ~mask) | (value & mask));
  }
  bool use_type_(bool linear) {
    // Linear: the chip follows the swing of the motor. Rotating: its effects are made for a fixed voltage.
    return this->change_(FEEDBACK, 0x80, linear ? 0x80 : 0) && this->change_(CONTROL3, 0x29, linear ? 0x08 : 0x28);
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
      if (!this->bus_->write(GO, 0) || !this->bus_->write(MODE, MODE_LEVEL) || !this->bus_->write(LEVEL, 0x80))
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
    this->bus_->write(LEVEL, 0);
    this->bus_->write(MODE, 0);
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
};

}  // namespace esphome::knob_remote
