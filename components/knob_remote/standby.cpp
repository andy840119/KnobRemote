#include "standby.h"

#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome::knob_remote {

static const char *const TAG = "knob_remote.standby";
static constexpr uint32_t DARK_AFTER_MS = 300;  ///< longer than Backlight::fade()
static constexpr uint8_t SLEEP_IN = 0x10, SLEEP_OUT = 0x11;
/// The chip needs it after each of the two commands
static constexpr uint32_t SCREEN_CHANGE_MS = 120;

void Standby::setup(lvgl::LvglComponent *lvgl) {
  this->lvgl_ = lvgl;
#ifdef CONFIG_PM_ENABLE
  if (esp_pm_lock_create(ESP_PM_CPU_FREQ_MAX, 0, "knob_screen", &this->full_speed_) != ESP_OK)
    this->full_speed_ = nullptr;
#endif
  this->set_full_speed_(true);
#ifdef KNOB_REMOTE_LIGHT_SLEEP
  if (this->wake_pins_.empty()) {
    if (esp_pm_lock_create(ESP_PM_NO_LIGHT_SLEEP, 0, "knob_pins", &this->awake_) == ESP_OK)
      esp_pm_lock_acquire(this->awake_);
  } else {
    this->wake_pins_.setup();
  }
#endif
}

void Standby::dump_config() const {
  ESP_LOGCONFIG(TAG, "Standby: the screen %s", this->send_ ? "sleeps" : "only turns its light off");
#ifdef CONFIG_PM_ENABLE
  ESP_LOGCONFIG(TAG, "  The processor slows down: %s", YESNO(this->full_speed_ != nullptr));
#else
  ESP_LOGCONFIG(TAG, "  The processor slows down: NO");
#endif
#ifdef KNOB_REMOTE_LIGHT_SLEEP
  ESP_LOGCONFIG(TAG, "  Light sleep: %s", YESNO(!this->wake_pins_.empty()));
#else
  ESP_LOGCONFIG(TAG, "  Light sleep: NO");
#endif
}

void Standby::set_screen_on(bool on) {
  const uint32_t now = millis();
  if (!on) {
    if (this->state_ == State::ON) {
      this->state_ = State::DARKENING;
      this->changed_at_ = now;
    }
    return;
  }
  if (this->state_ == State::RESTING) {
    this->set_full_speed_(true);
    this->watch_(false);
    if (this->send_) {
      if (now - this->changed_at_ < SCREEN_CHANGE_MS)
        delay(SCREEN_CHANGE_MS - (now - this->changed_at_));
      this->send_(SLEEP_OUT);
      this->backlight_.hold(SCREEN_CHANGE_MS);  // meanwhile the new picture is drawn and sent
    }
    this->lvgl_->set_paused(false, false);  // draws everything again
    ESP_LOGD(TAG, "Awake");
  }
  this->state_ = State::ON;
}

void Standby::loop(uint32_t now) {
  if (this->state_ == State::DARKENING && static_cast<int32_t>(now - this->changed_at_) >= (int32_t) DARK_AFTER_MS)
    this->rest_(now);
#ifdef KNOB_REMOTE_LIGHT_SLEEP
  if (this->state_ == State::RESTING && this->wake_pins_.take() && this->on_wake_)
    this->on_wake_();
#endif
}

void Standby::rest_(uint32_t now) {
  this->lvgl_->set_paused(true, false);
  this->frame_.finish();  // the bus of the screen has to be free
  if (this->send_)
    this->send_(SLEEP_IN);
  this->state_ = State::RESTING;
  this->changed_at_ = now;
  ESP_LOGD(TAG, "Resting");
  this->watch_(true);
  this->set_full_speed_(false);
}

/// The pins of the knob and the touchscreen: with true, a change only wakes the device
void Standby::watch_(bool watch) {
#ifdef KNOB_REMOTE_LIGHT_SLEEP
  if (this->wake_pins_.empty())
    return;
  if (watch) {
    if (this->on_watch_)
      this->on_watch_(true);
    this->wake_pins_.arm();
  } else {
    this->wake_pins_.disarm();
    if (this->on_watch_)
      this->on_watch_(false);
  }
#endif
}

void Standby::set_full_speed_(bool full) {
#ifdef CONFIG_PM_ENABLE
  if (this->full_speed_ == nullptr)
    return;
  if (full) {
    esp_pm_lock_acquire(this->full_speed_);
  } else {
    esp_pm_lock_release(this->full_speed_);
  }
#endif
}

}  // namespace esphome::knob_remote
