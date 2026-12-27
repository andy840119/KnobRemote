// The register values and their order come from the ES8389 driver of Espressif's esp_codec_dev 1.6.2, changed to
// ESPHome's I2C and reduced to the use without MCLK:
//
// SPDX-FileCopyrightText: 2025 Espressif Systems (Shanghai) CO LTD
// SPDX-License-Identifier: Apache-2.0
//
// The text of the license is in the file LICENSE of this folder.

#include "es8389.h"

#include <cmath>

#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

namespace esphome::es8389 {

static const char *const TAG = "es8389";

static constexpr uint8_t RESET = 0x00;
static constexpr uint8_t CLOCK_SOURCE = 0x02;
static constexpr uint8_t CLOCK_ON = 0x03;
static constexpr uint8_t I2S_FORMAT = 0x0C;
static constexpr uint8_t ADC_FORMAT = 0x20;
static constexpr uint8_t DAC_FORMAT = 0x40;  // bits 0 and 1: mute
static constexpr uint8_t DAC_VOLUME_LEFT = 0x46;
static constexpr uint8_t DAC_VOLUME_RIGHT = 0x47;
static constexpr uint8_t POWER = 0x69;
static constexpr uint8_t MIC_GAIN_LEFT = 0x72;
static constexpr uint8_t MIC_GAIN_RIGHT = 0x73;
static constexpr uint8_t MIC_INPUT = 1 << 4;  // both microphones are on their first input

static constexpr uint8_t DAC_MUTE = 0x03;
static constexpr uint8_t FORMAT_MASK = 0xFC;  // word length and I2S format
static constexpr uint8_t WORD_16 = 3 << 5;
static constexpr uint8_t WORD_32 = 4 << 5;

// The volume register has steps of 0.5 dB
static constexpr uint8_t VOLUME_0_DB = 191;
static constexpr float VOLUME_MIN_DB = -50.0f;

/// The clock settings for one sample rate and slot width
struct Clock {
  uint32_t sample_rate;
  uint8_t bits;
  uint8_t r04, r05, r06, r07, r08, r09, r0a, r0f, r11, r21, r22, r26, r30, r41, r42, r43, rf0, rf1, r16, r18, r19;
};

static constexpr Clock CLOCKS[] = {
    {16000, 16, 0x00, 0x55, 0x84, 0xD0, 0x01, 0xC1, 0x90, 0x00, 0x00, 0x1F, 0x7F,
     0xBF, 0xC0, 0xFF, 0x7F, 0x00, 0x12, 0x00, 0x12, 0x31, 0x0E},
    {16000, 32, 0x00, 0x45, 0x24, 0xC0, 0x01, 0xD1, 0x90, 0x00, 0x00, 0x1F, 0x7F,
     0xBF, 0xC0, 0xFF, 0x7F, 0x00, 0x12, 0x00, 0x12, 0x31, 0x0E},
    {44100, 16, 0x00, 0x45, 0xA4, 0xD0, 0x10, 0xD1, 0x80, 0x00, 0x00, 0x1F, 0x7F,
     0xBF, 0xC0, 0x7F, 0x7F, 0x00, 0x12, 0x00, 0x35, 0x91, 0x28},
    {44100, 32, 0x00, 0x51, 0x00, 0xC0, 0x10, 0xC1, 0x80, 0x00, 0x00, 0x1F, 0x7F,
     0xBF, 0xC0, 0x7F, 0x7F, 0x00, 0x12, 0x00, 0x35, 0x91, 0x28},
    {48000, 16, 0x00, 0x45, 0xA4, 0xD0, 0x10, 0xD1, 0x80, 0x00, 0x00, 0x1F, 0x7F,
     0xBF, 0xC0, 0x7F, 0x7F, 0x00, 0x12, 0x00, 0x35, 0x91, 0x28},
    {48000, 32, 0x00, 0x51, 0x04, 0xC0, 0x10, 0xC1, 0x80, 0x00, 0x00, 0x1F, 0x7F,
     0xBF, 0xC0, 0x7F, 0x7F, 0x00, 0x12, 0x00, 0x35, 0x91, 0x28},
};

// ---------------- Setup ----------------

void ES8389::setup() {
  if (!this->configure_())
    this->mark_failed(LOG_STR("Failed to initialize"));
}

bool ES8389::configure_() {
  static constexpr Register START[] = {
      {0xF3, 0x00}, {RESET, 0x7E}, {0xF3, 0x38}, {0x24, 0x64}, {0x25, 0x04}, {0x45, 0x03},
      // Analog part
      {0x60, 0x2A}, {0x61, 0xC9}, {0x62, 0x4F}, {0x63, 0x06}, {0x6B, 0x00}, {0x6D, 0x16}, {0x6E, 0xAA}, {0x6F, 0x66},
      {0x70, 0x99}, {0x23, 0x00}, {0x72, 0x10}, {0x73, 0x10}, {0x10, 0xC4}, {0x01, 0x08}, {0xF1, 0x00},
      // Timing of the state machine
      {0x12, 0x01}, {0x13, 0x01}, {0x14, 0x01}, {0x15, 0x01}, {0x16, 0x35}, {0x17, 0x09}, {0x18, 0x91}, {0x19, 0x28},
      {0x1A, 0x01}, {0x1B, 0x01}, {0x1C, 0x11},
      // Data format and clocks
      {0x2A, 0x00}, {ADC_FORMAT, WORD_16}, {DAC_FORMAT, WORD_16}, {0xF0, 0x01}, {CLOCK_SOURCE, 0x00}, {0x04, 0x00},
      {0x05, 0x10}, {0x06, 0x00}, {0x07, 0xC0}, {0x08, 0x00}, {0x09, 0xC0}, {0x0A, 0x80}, {0x0B, 0x04},
      {I2S_FORMAT, 0x01}, {0x0D, 0x00}, {0x0F, 0x10}, {0x21, 0x1F}, {0x22, 0x7F}, {0x2F, 0xC0}, {0x30, 0xF4},
      {0x31, 0x00}, {0x44, 0x00}, {0x41, 0x7F}, {0x42, 0x7F}, {0x43, 0x10}, {0x49, 0x0F}, {0x4C, 0xC0},
      {RESET, 0x00}, {CLOCK_ON, 0xC1}, {RESET, 0x01}, {0x4D, 0x00},
      // Levels, all 0 dB
      {0x26, 191}, {0x27, 191}, {0x28, 191}, {DAC_VOLUME_LEFT, VOLUME_0_DB}, {DAC_VOLUME_RIGHT, VOLUME_0_DB},
      {0x48, 190},
      // The clock comes from BCLK, and the ESP32 is the master
      {CLOCK_SOURCE, 0x40}, {0xF0, 0x12},
  };
  const uint8_t word = this->bits_per_sample_ == 32 ? WORD_32 : WORD_16;
  return this->write_all_(START) && this->write_byte(MIC_GAIN_LEFT, MIC_INPUT | this->mic_gain_) &&
         this->write_byte(MIC_GAIN_RIGHT, MIC_INPUT | this->mic_gain_) && this->configure_clock_() &&
         this->update_(ADC_FORMAT, FORMAT_MASK, word) &&
         this->update_(DAC_FORMAT, FORMAT_MASK, word) && this->update_(I2S_FORMAT, 0xE0, 0x00);
}

bool ES8389::configure_clock_() {
  for (const Clock &c : CLOCKS) {
    if (c.sample_rate != this->sample_rate_ || c.bits != this->bits_per_sample_)
      continue;
    return this->write_byte(0x04, c.r04) && this->write_byte(0x05, c.r05) && this->write_byte(0x06, c.r06) &&
           this->write_byte(0x07, c.r07) && this->write_byte(0x08, c.r08) && this->write_byte(0x09, c.r09) &&
           this->write_byte(0x0A, c.r0a) && this->update_(0x0F, 0xC0, c.r0f) && this->write_byte(0x11, c.r11) &&
           this->write_byte(0x21, c.r21) && this->write_byte(0x22, c.r22) && this->write_byte(0x26, c.r26) &&
           this->update_(0x30, 0xC0, c.r30) && this->write_byte(0x41, c.r41) && this->write_byte(0x42, c.r42) &&
           this->update_(0x43, 0x81, c.r43) && this->update_(0xF0, 0x73, c.rf0) && this->write_byte(0xF1, c.rf1) &&
           this->write_byte(0x16, c.r16) && this->write_byte(0x18, c.r18) && this->write_byte(0x19, c.r19);
  }
  return false;
}

void ES8389::dump_config() {
  ESP_LOGCONFIG(TAG, "ES8389 audio codec: %u Hz, %u bit", static_cast<unsigned>(this->sample_rate_),
                this->bits_per_sample_);
  LOG_I2C_DEVICE(this);
  if (this->is_failed())
    ESP_LOGE(TAG, "  Failed");
}

// ---------------- Speaker and microphones ----------------

/// The clock of the codec stops with the I2S clock, so its converters are started again every time
bool ES8389::start_converters_() {
  static constexpr Register RESTART[] = {{CLOCK_ON, 0x00}, {RESET, 0x7E}, {0x4D, 0x00}};
  static constexpr Register POWER_UP[] = {{0x61, 0xD9},     {0x64, 0x8F}, {0x10, 0xE4}, {RESET, 0x01},
                                          {CLOCK_ON, 0xC3}, {0x24, 0x6A}, {0x25, 0x0A}};
  return this->update_(DAC_FORMAT, DAC_MUTE, DAC_MUTE) && this->write_all_(RESTART) &&
                  this->update_(POWER, 0x20, 0x20) && this->write_all_(POWER_UP) && this->set_mute_(this->is_muted_);
}

void ES8389::on_audio_started() {
  if (!this->is_failed() && !this->start_converters_())
    ESP_LOGW(TAG, "Starting the speaker failed");
}

#ifdef USE_MICROPHONE
/// Unlike a speaker, a microphone does not tell the codec that its clock runs
void ES8389::loop() {
  const bool running = this->microphone_ != nullptr && this->microphone_->is_running();
  if (running && !this->microphone_running_ && !this->start_converters_())
    ESP_LOGW(TAG, "Starting the microphones failed");
  this->microphone_running_ = running;
}
#endif

bool ES8389::set_volume(float volume) {
  this->volume_ = clamp(volume, 0.0f, 1.0f);
  const float db = VOLUME_MIN_DB * (1.0f - this->volume_);
  const uint8_t value = this->volume_ == 0.0f ? 0 : static_cast<uint8_t>(VOLUME_0_DB + std::lround(db * 2));
  return this->write_byte(DAC_VOLUME_LEFT, value) && this->write_byte(DAC_VOLUME_RIGHT, value);
}

bool ES8389::set_mute_(bool mute) {
  this->is_muted_ = mute;
  return this->update_(DAC_FORMAT, DAC_MUTE, mute ? DAC_MUTE : 0);
}

// ---------------- Registers ----------------

template<size_t N> bool ES8389::write_all_(const Register (&registers)[N]) {
  for (const Register &item : registers) {
    if (!this->write_byte(item.address, item.value))
      return false;
  }
  return true;
}

bool ES8389::update_(uint8_t address, uint8_t mask, uint8_t value) {
  uint8_t old;
  return this->read_byte(address, &old) && this->write_byte(address, (old & ~mask) | (value & mask));
}

}  // namespace esphome::es8389
