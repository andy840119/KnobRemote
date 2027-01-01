#ifdef USE_ESP32

#include "voltage_sensor.h"

#include <esp_adc/adc_cali_scheme.h>
#include <esp_ipc.h>

#include <cmath>

#include "esphome/core/log.h"

namespace esphome::esp32s31_adc {

static const char *const TAG = "esp32s31_adc";
static constexpr int WIFI_CORE = 0;

void VoltageSensor::setup() {
  const esp_err_t err = this->start_();
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "Starting the ADC failed: %s", esp_err_to_name(err));
    this->mark_failed();
  }
}

esp_err_t VoltageSensor::start_() {
  esp_err_t err = adc_oneshot_io_to_channel(this->pin_, &this->unit_, &this->channel_);
  if (err != ESP_OK)
    return err;
  adc_oneshot_unit_init_cfg_t unit = {};
  unit.unit_id = this->unit_;
  err = adc_oneshot_new_unit(&unit, &this->adc_);
  if (err != ESP_OK)
    return err;
  adc_oneshot_chan_cfg_t channel = {};
  channel.atten = ADC_ATTEN_DB_0;  // the only one of this chip
  channel.bitwidth = ADC_BITWIDTH_DEFAULT;
  err = adc_oneshot_config_channel(this->adc_, this->channel_, &channel);
  if (err != ESP_OK)
    return err;
  adc_cali_line_fitting_config_t calibration = {};
  calibration.unit_id = this->unit_;
  calibration.atten = channel.atten;
  calibration.bitwidth = channel.bitwidth;
  return adc_cali_create_scheme_line_fitting(&calibration, &this->calibration_);
}

/// Reads on the core of the Wi-Fi. ESP-IDF 6.1 takes two locks for it, and the Wi-Fi takes the same two in the other order
/// when it measures the temperature of the chip. On two cores, each could wait for the other forever, until the watchdog
/// restarts the device. On one core, they cannot interrupt each other. See
/// https://github.com/espressif/esp-idf/issues/19433, when that is solved this can be a plain adc_oneshot_read().
esp_err_t VoltageSensor::read_(int *raw) {
  struct Reading {
    const VoltageSensor *sensor;
    int *raw;
    esp_err_t err;
  } reading{this, raw, ESP_FAIL};
  const esp_err_t err = esp_ipc_call_blocking(
      WIFI_CORE,
      [](void *arg) {
        auto *reading = static_cast<Reading *>(arg);
        reading->err = adc_oneshot_read(reading->sensor->adc_, reading->sensor->channel_, reading->raw);
      },
      &reading);
  return err != ESP_OK ? err : reading.err;
}

/// The bits of a raw value have special weights, so only the voltages can be averaged
void VoltageSensor::update() {
  int sum = 0;
  for (int i = 0; i < this->samples_; i++) {
    int raw, millivolts;
    esp_err_t err = this->read_(&raw);
    if (err == ESP_OK)
      err = adc_cali_chan_raw_to_voltage(this->calibration_, this->channel_, raw, &millivolts);
    if (err != ESP_OK) {
      ESP_LOGW(TAG, "Reading failed: %s", esp_err_to_name(err));
      this->publish_state(NAN);
      return;
    }
    sum += millivolts;
  }
  this->publish_state(sum / 1000.0f / this->samples_);
}

void VoltageSensor::dump_config() {
  LOG_SENSOR("", "Voltage", this);
  ESP_LOGCONFIG(TAG, "  Pin: GPIO%d (ADC%d, channel %d)", this->pin_, this->unit_ + 1, this->channel_);
  LOG_UPDATE_INTERVAL(this);
}

}  // namespace esphome::esp32s31_adc

#endif
