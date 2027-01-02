#include "knob_sensor.h"

#if defined(USE_ESP32) && defined(USE_SENSOR)

#include <driver/gpio.h>

#include "esphome/core/log.h"

namespace esphome::knob_remote {

static const char *const TAG = "knob_remote.sensor";
static constexpr uint64_t SAMPLE_US = 1000;

static constexpr int COUNTER_LIMIT = 1000;  // it starts at zero again, which is fine
static constexpr uint32_t GLITCH_NS = 1000;  // shorter is noise and not the switch

bool KnobSensor::Line::setup() {
  const auto gpio = static_cast<gpio_num_t>(this->pin);
  pcnt_unit_config_t unit{};
  unit.low_limit = -COUNTER_LIMIT;
  unit.high_limit = COUNTER_LIMIT;
  pcnt_chan_config_t channel_config{};
  channel_config.edge_gpio_num = gpio;
  channel_config.level_gpio_num = GPIO_NUM_NC;
  pcnt_channel_handle_t channel;
  pcnt_glitch_filter_config_t filter{};
  filter.max_glitch_ns = GLITCH_NS;
  return pcnt_new_unit(&unit, &this->counter) == ESP_OK &&
         pcnt_new_channel(this->counter, &channel_config, &channel) == ESP_OK &&
         pcnt_channel_set_edge_action(channel, PCNT_CHANNEL_EDGE_ACTION_HOLD, PCNT_CHANNEL_EDGE_ACTION_INCREASE) ==
             ESP_OK &&
         pcnt_unit_set_glitch_filter(this->counter, &filter) == ESP_OK &&
         gpio_set_pull_mode(gpio, GPIO_PULLUP_ONLY) == ESP_OK && pcnt_unit_enable(this->counter) == ESP_OK &&
         pcnt_unit_clear_count(this->counter) == ESP_OK && pcnt_unit_start(this->counter) == ESP_OK;
}

/// A running counter keeps the chip awake
void KnobSensor::Line::run(bool on) {
  if (on) {
    pcnt_unit_enable(this->counter);
    pcnt_unit_start(this->counter);
  } else {
    pcnt_unit_stop(this->counter);
    pcnt_unit_disable(this->counter);
  }
}

bool KnobSensor::Line::is_low() const { return gpio_get_level(static_cast<gpio_num_t>(this->pin)) == 0; }

bool KnobSensor::Line::has_pulsed() {
  int count = this->count;
  pcnt_unit_get_count(this->counter, &count);
  const bool pulsed = count != this->count;
  this->count = count;
  return pulsed;
}

void KnobSensor::sample(void *arg) {
  auto *knob = static_cast<KnobSensor *>(arg);
  // Both in any case, because reading a counter also remembers its value
  const bool right_pulsed = knob->right_.has_pulsed(), left_pulsed = knob->left_.has_pulsed();
  knob->position_ += knob->switch_.sample(knob->right_.is_low(), knob->left_.is_low(), right_pulsed, left_pulsed);
}

void KnobSensor::setup() {
  esp_timer_create_args_t timer{};
  timer.callback = KnobSensor::sample;
  timer.arg = this;
  timer.name = "knob";
  timer.skip_unhandled_events = true;
  if (!this->right_.setup() || !this->left_.setup() || esp_timer_create(&timer, &this->timer_) != ESP_OK ||
      esp_timer_start_periodic(this->timer_, SAMPLE_US) != ESP_OK) {
    this->mark_failed();
    return;
  }
  this->publish_state(0);
}

void KnobSensor::rest() {
  if (this->is_failed())
    return;
  esp_timer_stop(this->timer_);
  this->right_.run(false);
  this->left_.run(false);
}

void KnobSensor::resume() {
  if (this->is_failed())
    return;
  this->switch_ = {};  // the movement that woke the device is not a step
  this->right_.run(true);
  this->left_.run(true);
  esp_timer_start_periodic(this->timer_, SAMPLE_US);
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
  ESP_LOGCONFIG(TAG, "  Right: GPIO%d, left: GPIO%d", this->right_.pin, this->left_.pin);
}

}  // namespace esphome::knob_remote

#endif
