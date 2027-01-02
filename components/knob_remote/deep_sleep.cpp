#include "deep_sleep.h"

#if defined(USE_ESP32) && defined(USE_SENSOR)

#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include <esp_private/esp_gpio_reserve.h>
#include <esp_sleep.h>
#include <soc/soc_caps.h>

#include "esphome/core/application.h"
#include "esphome/core/log.h"

#if SOC_PM_SUPPORT_EXT1_WAKEUP && SOC_RTCIO_INPUT_OUTPUT_SUPPORTED && SOC_GPIO_SUPPORT_HOLD_SINGLE_IO_IN_DSLP
#define KNOB_REMOTE_DEEP_SLEEP
#endif

namespace esphome::knob_remote {

static const char *const TAG = "knob_remote.deep_sleep";

#ifdef KNOB_REMOTE_DEEP_SLEEP
/// Every pin that this program drives. Not the ones of the flash and the PSRAM.
template<typename F> static void for_each_output(F &&function) {
  for (int i = 0; i < GPIO_NUM_MAX; i++) {
    const auto pin = static_cast<gpio_num_t>(i);
    gpio_io_config_t config;
    if (GPIO_IS_VALID_OUTPUT_GPIO(pin) && !esp_gpio_is_reserved(1ULL << i) &&
        gpio_get_io_config(pin, &config) == ESP_OK && config.oe)
      function(pin);
  }
}
#endif

void DeepSleep::setup() {
#ifdef KNOB_REMOTE_DEEP_SLEEP
  if (!(esp_sleep_get_wakeup_causes() & BIT(ESP_SLEEP_WAKEUP_EXT1)))
    return;
  ESP_LOGI(TAG, "The knob ended the deep sleep");
  for (int i = 0; i < GPIO_NUM_MAX; i++) {
    const auto pin = static_cast<gpio_num_t>(i);
    if (GPIO_IS_VALID_OUTPUT_GPIO(pin) && !esp_gpio_is_reserved(1ULL << i))
      gpio_hold_dis(pin);
  }
  if (this->knob_ == nullptr)
    return;
  for (const int pin : {this->knob_->right_pin(), this->knob_->left_pin()})
    rtc_gpio_deinit(static_cast<gpio_num_t>(pin));
#endif
}

bool DeepSleep::is_possible() const {
#ifdef KNOB_REMOTE_DEEP_SLEEP
  if (this->knob_ == nullptr)
    return false;
  for (const int pin : {this->knob_->right_pin(), this->knob_->left_pin()}) {
    if (pin < 0 || !esp_sleep_is_valid_wakeup_gpio(static_cast<gpio_num_t>(pin)))
      return false;
  }
  return true;
#else
  return false;
#endif
}

void DeepSleep::start() {
#ifdef KNOB_REMOTE_DEEP_SLEEP
  uint64_t mask = 0;
  for (const int pin : {this->knob_->right_pin(), this->knob_->left_pin()}) {
    if (gpio_get_level(static_cast<gpio_num_t>(pin)) != 0)
      mask |= 1ULL << pin;
  }
  if (mask == 0)
    return;
  ESP_LOGI(TAG, "Deep sleep until the knob moves");
  App.run_safe_shutdown_hooks();
  App.run_powerdown_hooks();
  // The lines are high while the knob rests. The pull-ups of the chip only work with this part of it on.
  esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);
  for (const int number : {this->knob_->right_pin(), this->knob_->left_pin()}) {
    const auto pin = static_cast<gpio_num_t>(number);
    rtc_gpio_init(pin);
    rtc_gpio_set_direction(pin, RTC_GPIO_MODE_INPUT_ONLY);
    rtc_gpio_pulldown_dis(pin);
    rtc_gpio_pullup_en(pin);
  }
  // Otherwise the pins would float, and the light of the screen or the amplifier could turn on
  for_each_output([](gpio_num_t pin) { gpio_hold_en(pin); });
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  esp_sleep_enable_ext1_wakeup_io(mask, ESP_EXT1_WAKEUP_ANY_LOW);
  esp_deep_sleep_start();
#endif
}

}  // namespace esphome::knob_remote

#endif
