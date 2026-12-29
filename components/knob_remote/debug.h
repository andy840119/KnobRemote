#pragma once

#include <cstdint>
#include <string>

#include "frame.h"
#include "monitor.h"

namespace esphome::knob_remote {

/// The tools of the debug menu on the web page. They work with everything that the device shows: the speed on its
/// screen, a recording of it, and a copy of the picture. Any part can add what it receives with event().
class Debug {
 public:
  explicit Debug(Frame &frame) : frame_(frame) { frame.set_monitor(&this->monitor_); }

  /// Returns true when there is a new answer for the web page
  bool loop(uint32_t now);
  /// The settings, which part of the web page is open makes no difference to them. Only while something is measured,
  /// "measured" has the results.
  std::string to_json() const;
  /// JSON. "monitor" has any of fps, chart and cpu, "redraw" is true or false, and "record" the seconds of a new recording, or 0 to stop. Returns
  /// true when everything has to be drawn again.
  bool on_command(const std::string &json);

  /// Draw the whole screen all the time, to see how fast it can be
  bool is_redrawing() const { return this->monitor_.is_redrawing(); }
  /// Pictures are drawn or sent in another way from now on, so what was measured before says nothing about them
  void forget() { this->monitor_.forget(); }
  /// Do not disturb the device
  bool is_measuring() const { return this->monitor_.is_measuring(); }
  bool is_recording() const { return this->recorder().is_running(); }
  const Recorder &recorder() const { return this->monitor_.recorder(); }

  /// The device received something. The texts are not escaped.
  void event(const char *kind, const char *detail, int value);
  /// For every report of the touchscreen
  void touched(int x, int y, uint32_t now);
  void released();

 protected:
  Frame &frame_;
  Monitor monitor_;
  uint32_t touches_{0}, touched_at_{0}, touched_since_{0};  ///< reports while the finger is there
  int touch_rate_{0};  ///< of them in a second, for the last finger. 0: not known
};

}  // namespace esphome::knob_remote
