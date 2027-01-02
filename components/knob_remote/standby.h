#pragma once

#include <cstdint>
#include <functional>

#include "backlight.h"
#include "frame.h"

#include "esphome/components/lvgl/lvgl_esphome.h"
#include "esphome/core/defines.h"

#ifdef USE_ESP32
#include <sdkconfig.h>
#ifdef CONFIG_PM_ENABLE
#include <esp_pm.h>
#endif
#endif

namespace esphome::knob_remote {

/// Saves power while the screen is off: nothing is drawn, the chip of the screen sleeps, and the processor may slow
/// down when it has nothing to do. The network, the timers and the input go on. While the screen is on, the processor
/// always has its full speed.
class Standby {
 public:
  Standby(Frame &frame, Backlight &backlight) : frame_(frame), backlight_(backlight) {}

  /// The chip of the screen, a `mipi_spi` with four data lines. Without it, only its light turns off.
  template<typename T> void set_screen(T *screen) {
    this->send_ = [screen](uint8_t command) {
      screen->enable();
      screen->write_cmd_addr_data(8, 0x02, 24, command << 8, nullptr, 0);
      screen->disable();
    };
  }

  bool is_resting() const { return this->state_ == State::RESTING; }

  void setup(lvgl::LvglComponent *lvgl);
  void dump_config() const;
  /// The light has just been told to turn off or on
  void set_screen_on(bool on);
  void loop(uint32_t now);

 protected:
  enum class State : uint8_t { ON, DARKENING, RESTING };

  void rest_(uint32_t now);
  void set_full_speed_(bool full);

  Frame &frame_;
  Backlight &backlight_;
  lvgl::LvglComponent *lvgl_{nullptr};
  std::function<void(uint8_t command)> send_;
  State state_{State::ON};
  uint32_t changed_at_{0};  ///< when it became DARKENING or RESTING
#ifdef CONFIG_PM_ENABLE
  esp_pm_lock_handle_t full_speed_{nullptr};
#endif
};

}  // namespace esphome::knob_remote
