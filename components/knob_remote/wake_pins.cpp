#include "wake_pins.h"

#ifdef KNOB_REMOTE_LIGHT_SLEEP

#include <cstdint>

#include <esp_pm.h>
#include <esp_private/esp_gpio_reserve.h>
#include <esp_sleep.h>

#include "esphome/core/application.h"
#include "esphome/core/log.h"

namespace esphome::knob_remote {

static const char *const TAG = "knob_remote.wake_pins";

void WakePins::setup() {
  // The chip lets its pins float while it sleeps, unless it is told not to. Then the light of the screen could glow, or
  // the screen could be reset. Not the pins of the flash and the PSRAM, which the system takes care of.
  for (int i = 0; i < GPIO_NUM_MAX; i++) {
    const auto pin = static_cast<gpio_num_t>(i);
    gpio_io_config_t config;
    if (GPIO_IS_VALID_OUTPUT_GPIO(pin) && !esp_gpio_is_reserved(1ULL << i) &&
        gpio_get_io_config(pin, &config) == ESP_OK && config.oe)
      gpio_sleep_sel_dis(pin);
  }
  esp_pm_sleep_cbs_register_config_t callbacks{};
  callbacks.exit_cb = on_wake_;
  if (esp_pm_light_sleep_register_cbs(&callbacks) != ESP_OK)
    ESP_LOGW(TAG, "A short touch may not wake the device");
}

void WakePins::arm() {
  woken_ = false;
  for (const gpio_num_t pin : this->pins_) {
    // The knob can rest between two steps, where its line stays low
    const auto level = gpio_get_level(pin) == 0 ? GPIO_INTR_HIGH_LEVEL : GPIO_INTR_LOW_LEVEL;
    gpio_intr_disable(pin);
    gpio_isr_handler_add(pin, on_level_, reinterpret_cast<void *>(static_cast<intptr_t>(pin)));
    gpio_wakeup_enable(pin, level);
    gpio_intr_enable(pin);
  }
  esp_sleep_enable_gpio_wakeup();
}

void WakePins::disarm() {
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_GPIO);
  for (const gpio_num_t pin : this->pins_) {
    gpio_intr_disable(pin);
    gpio_wakeup_disable(pin);
    gpio_isr_handler_remove(pin);
    gpio_set_intr_type(pin, GPIO_INTR_DISABLE);
  }
}

/// The level stays for a while, so once is enough
void IRAM_ATTR WakePins::on_level_(void *pin) {
  gpio_intr_disable(static_cast<gpio_num_t>(reinterpret_cast<intptr_t>(pin)));
  woken_ = true;
  BaseType_t task_woken = pdFALSE;
  Application::wake_loop_isrsafe(&task_woken);
  portYIELD_FROM_ISR(task_woken);
}

/// The touchscreen can have finished its short pulse before the chip is awake enough for an interrupt. This runs in the
/// idle task, so it only leaves a note.
esp_err_t IRAM_ATTR WakePins::on_wake_(int64_t slept_us, void *self) {
  if (esp_sleep_get_wakeup_causes() & BIT(ESP_SLEEP_WAKEUP_GPIO))
    woken_ = true;
  return ESP_OK;
}

}  // namespace esphome::knob_remote

#endif
