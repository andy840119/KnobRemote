#pragma once

#ifdef USE_ESP32

#include <esp_adc/adc_cali.h>
#include <esp_adc/adc_oneshot.h>

#include "esphome/components/sensor/sensor.h"
#include "esphome/core/component.h"

namespace esphome::esp32s31_adc {

/// The voltage at a pin, with the calibration that is stored in the chip
class VoltageSensor : public sensor::Sensor, public PollingComponent {
 public:
  void set_pin(int pin) { this->pin_ = pin; }
  void set_samples(int samples) { this->samples_ = samples; }

  void setup() override;
  void update() override;
  void dump_config() override;

 protected:
  esp_err_t start_();
  esp_err_t read_(int *raw);

  int pin_{0};
  int samples_{8};
  adc_unit_t unit_{ADC_UNIT_1};
  adc_channel_t channel_{ADC_CHANNEL_0};
  adc_oneshot_unit_handle_t adc_{nullptr};
  adc_cali_handle_t calibration_{nullptr};
};

}  // namespace esphome::esp32s31_adc

#endif
