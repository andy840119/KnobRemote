#pragma once

#include "esphome/core/defines.h"

#ifdef USE_I2C
#include "motor.h"

#include "esphome/components/i2c/i2c.h"

namespace esphome::knob_remote {

class MotorI2C final : public i2c::I2CDevice, public MotorBus {
 public:
  bool read(uint8_t reg, uint8_t *value) override { return this->read_byte(reg, value); }
  bool write(uint8_t reg, uint8_t value) override { return this->write_byte(reg, value); }
};

}  // namespace esphome::knob_remote
#endif
