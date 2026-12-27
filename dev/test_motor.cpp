// Checks how the kind of vibration motor is found, with a simulated DRV2605L.
//
//   g++ -std=c++20 -o /tmp/test_motor dev/test_motor.cpp && /tmp/test_motor

#include <cstdio>

#include "../components/knob_remote/motor.h"

using namespace esphome::knob_remote;
using Result = Motor::Result;

struct Chip : MotorBus {
  enum class Has { LINEAR, ROTATING, NOTHING } has;
  bool answers = true;
  uint8_t reg[256]{};
  uint32_t now = 0, started = 0;

  explicit Chip(Has has) : has(has) {
    this->reg[0x00] = 0xE0;
    this->reg[0x01] = 0x40;
    this->reg[0x1A] = 0x36;
    this->reg[0x1B] = 0x93;
    this->reg[0x1D] = 0xA0;
    this->reg[0x1E] = 0x20;
  }
  bool linear_mode() const { return this->reg[0x1A] & 0x80; }
  bool read(uint8_t r, uint8_t *value) override {
    if (!this->answers)
      return false;
    if (r == 0x0C && this->reg[r] && this->reg[1] == 7 && this->now - this->started > 1000) {
      this->reg[r] = 0;
      const bool ok = this->has == (this->linear_mode() ? Has::LINEAR : Has::ROTATING);
      this->reg[0] = ok ? 0xE0 : 0xE8;
      this->reg[0x18] = 0x0D;
      this->reg[0x19] = 0x81;
    }
    if (r == 0x22 && this->reg[1] == 5) {
      // Only a linear motor has its own frequency (170 Hz). Otherwise the chip keeps the one it tried.
      const float half = this->has == Has::LINEAR ? 2.94f : (this->reg[0x1B] & 0x1F) * 0.1f + 0.5f;
      *value = static_cast<uint8_t>(half * 2000 / 98.46f);
      return true;
    }
    *value = this->reg[r];
    return true;
  }
  bool write(uint8_t r, uint8_t value) override {
    if (!this->answers)
      return false;
    if (r == 0x0C && value)
      this->started = this->now;
    this->reg[r] = value;
    return true;
  }
};

static int failures = 0;
static void expect(const char *name, bool ok) {
  printf("%s %s\n", ok ? "ok  " : "FAIL", name);
  failures += !ok;
}

static uint32_t run(Chip &chip, Motor &motor) {
  motor.check(chip.now);
  const uint32_t start = chip.now;
  while (motor.is_checking() && chip.now - start < 20000) {
    chip.now += 16;
    motor.loop(chip.now);
  }
  return chip.now - start;
}

int main() {
  {
    Chip chip(Chip::Has::LINEAR);
    Motor motor(&chip);
    motor.settings.linear = false;
    const uint32_t ms = run(chip, motor);
    printf("     %u ms, %d and %d Hz\n", ms, motor.measured(0), motor.measured(1));
    expect("a linear motor is found", motor.result() == Result::LINEAR && motor.settings.linear);
    expect("its calibration is kept", motor.settings.calibrated && motor.settings.back_emf == 0x81);
    expect("the chip is ready to play", chip.reg[1] == 0 && chip.reg[3] == 6 && chip.linear_mode() && chip.reg[2] == 0);
    motor.play(24);
    expect("an effect plays", chip.reg[4] == 24 && chip.reg[5] == 0 && chip.reg[0x0C] == 1);
  }
  {
    Chip chip(Chip::Has::ROTATING);
    Motor motor(&chip);
    run(chip, motor);
    printf("     %d and %d Hz\n", motor.measured(0), motor.measured(1));
    expect("a rotating motor is found", motor.result() == Result::ROTATING && !motor.settings.linear);
    expect("it uses its own library", chip.reg[3] == 1 && !chip.linear_mode() && (chip.reg[0x1D] & 0x21) == 0x20);
  }
  {
    Chip chip(Chip::Has::NOTHING);
    Motor motor(&chip);
    run(chip, motor);
    expect("without a motor nothing changes",
           motor.result() == Result::UNKNOWN && motor.settings.linear && !motor.settings.calibrated);
  }
  {
    Chip chip(Chip::Has::LINEAR);
    Motor motor(&chip);
    chip.answers = false;
    run(chip, motor);
    expect("a chip that does not answer", motor.result() == Result::NO_ANSWER && !motor.is_ready());
    chip.answers = true;
    for (int i = 0; i < 100; i++)
      motor.loop(chip.now += 16);
    expect("it is found later", motor.is_ready());
  }
  return failures != 0;
}
