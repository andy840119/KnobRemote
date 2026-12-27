#pragma once

#include "esphome/components/audio_dac/audio_dac.h"
#include "esphome/components/i2c/i2c.h"
#include "esphome/core/component.h"
#include "esphome/core/defines.h"

#ifdef USE_MICROPHONE
#include "esphome/components/microphone/microphone.h"
#endif

namespace esphome::es8389 {

/// An ES8389 codec. The I2S data belongs to ESPHome's i2s_audio speaker and microphone, which take turns.
class ES8389 final : public audio_dac::AudioDac, public Component, public i2c::I2CDevice {
 public:
  void set_sample_rate(uint32_t sample_rate) { this->sample_rate_ = sample_rate; }
  void set_bits_per_sample(uint8_t bits) { this->bits_per_sample_ = bits; }

  /// The register value of the gain, see audio_dac.py
  void set_mic_gain(uint8_t gain) { this->mic_gain_ = gain; }
#ifdef USE_MICROPHONE
  void set_microphone(microphone::Microphone *microphone) { this->microphone_ = microphone; }
  void loop() override;
#endif

  void setup() override;
  void dump_config() override;
  // Before the speaker, which sets the volume in its own setup()
  float get_setup_priority() const override { return setup_priority::IO; }

  bool set_mute_off() override { return this->set_mute_(false); }
  bool set_mute_on() override { return this->set_mute_(true); }
  bool is_muted() override { return this->is_muted_; }
  bool set_volume(float volume) override;
  float volume() override { return this->volume_; }
  void on_audio_started() override;

 protected:
  struct Register {
    uint8_t address, value;
  };
  template<size_t N> bool write_all_(const Register (&registers)[N]);
  bool update_(uint8_t address, uint8_t mask, uint8_t value);
  bool configure_();
  bool configure_clock_();
  bool start_converters_();
  bool set_mute_(bool mute);

  uint32_t sample_rate_{48000};
  uint8_t bits_per_sample_{32};
  float volume_{1.0f};
  uint8_t mic_gain_{0};
#ifdef USE_MICROPHONE
  microphone::Microphone *microphone_{nullptr};
  bool microphone_running_{false};
#endif
};

}  // namespace esphome::es8389
