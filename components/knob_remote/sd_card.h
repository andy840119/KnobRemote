#pragma once

#include <atomic>
#include <cstdint>

#include "sd_file.h"

#include "esphome/core/defines.h"

namespace esphome::knob_remote {

/// Tests the slot for an SD card with a small file. The card is only used while the test runs, never formatted, and
/// its other files are left alone. In the simulator, the folder in KNOB_REMOTE_SD is the card.
class SdCard {
 public:
  enum class State : uint8_t { IDLE, TESTING, PASSED, FAILED };
  static constexpr const char *STATE_KEYS[] = {"idle", "testing", "passed", "failed"};
  static constexpr const char *ERROR_KEYS[] = {"",      "no_card", "card",    "format",
                                               "write", "read",    "content", "remove"};  // as SdError

  struct Pins {
    int clk, cmd, data[4];
  };
  void set_pins(const Pins &pins) { this->pins_ = pins; }

  /// Takes up to a few seconds, on its own task. Does nothing while a test runs.
  void start();
  /// Returns true when the test has ended
  bool loop();

  State state() const { return this->state_; }
  SdError error() const { return this->error_; }
  /// The size of the card, 0 when it is not known
  uint32_t megabytes() const { return this->state_ == State::TESTING ? 0 : this->megabytes_; }

 protected:
  SdError run_();

  Pins pins_{};
  State state_{State::IDLE};
  // Written by the task of the test, and read by the others after it has set `done_`
  SdError error_{SdError::NONE};
  uint32_t megabytes_{0};
  std::atomic<bool> done_{false};
};

}  // namespace esphome::knob_remote
