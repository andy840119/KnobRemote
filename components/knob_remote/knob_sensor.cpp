#include "knob_sensor.h"

#if defined(USE_ESP32) && defined(USE_SENSOR)

#include <driver/gpio.h>

#include "esphome/core/log.h"

namespace esphome::knob_remote {

static const char *const TAG = "knob_remote.sensor";
static constexpr uint64_t SAMPLE_US = 1000;

void KnobSensor::sample(void *arg) {
  auto *knob = static_cast<KnobSensor *>(arg);
  knob->position_ += knob->switch_.sample(gpio_get_level(static_cast<gpio_num_t>(knob->right_)) == 0,
                                          gpio_get_level(static_cast<gpio_num_t>(knob->left_)) == 0);
}

void KnobSensor::setup() {
  gpio_config_t pins{};
  pins.pin_bit_mask = (1ULL << this->right_) | (1ULL << this->left_);
  pins.mode = GPIO_MODE_INPUT;
  pins.pull_up_en = GPIO_PULLUP_ENABLE;
  pins.intr_type = GPIO_INTR_DISABLE;
  esp_timer_create_args_t timer{};
  timer.callback = KnobSensor::sample;
  timer.arg = this;
  timer.name = "knob";
  timer.skip_unhandled_events = true;
  if (gpio_config(&pins) != ESP_OK || esp_timer_create(&timer, &this->timer_) != ESP_OK ||
      esp_timer_start_periodic(this->timer_, SAMPLE_US) != ESP_OK) {
    this->mark_failed();
    return;
  }
  this->publish_state(0);
}

void KnobSensor::loop() {
  const int position = this->position_.load();
  if (position == this->published_)
    return;
  this->published_ = position;
  this->publish_state(position);
}

void KnobSensor::dump_config() {
  LOG_SENSOR("", "Knob", this);
  ESP_LOGCONFIG(TAG, "  Right: GPIO%d, left: GPIO%d", this->right_, this->left_);
}

}  // namespace esphome::knob_remote

#endif
