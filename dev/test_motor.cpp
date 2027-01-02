// Checks how the kind of vibration motor is found, and the timing of the custom vibration, with a simulated DRV2605L.
//
//   g++ -std=c++20 -o /tmp/test_motor dev/test_motor.cpp && /tmp/test_motor

#include <cstdio>
#include <utility>
#include <vector>

#include "../components/knob_remote/motor.h"

using namespace esphome::knob_remote;
using Result = Motor::Result;

struct Chip : MotorBus {
  enum class Has { LINEAR, ROTATING, NOTHING } has;
  bool answers = true;
  uint8_t reg[256]{};
  bool open_loop = false;  // at the last push
  uint32_t now = 0, started = 0;
  std::vector<std::pair<uint32_t, int>> levels;  // when the chip got a new one, -1 is off

  explicit Chip(Has has) : has(has) {
    this->reg[0x00] = 0xE0;
    this->reg[0x01] = 0x40;
    this->reg[0x1A] = 0x36;
    this->reg[0x1B] = 0x93;
    this->reg[0x1C] = 0xF5;
    this->reg[0x1D] = 0xA0;
    this->reg[0x1E] = 0x20;
  }
  /// The bidirectional mode gives a linear motor nothing at 0x80 and below
  bool is_driven() const { return this->reg[2] > (this->reg[0x1C] & 0x80 ? 0x80 : 0); }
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
    if (r == 0x22 && this->reg[1] == 5 && this->is_driven()) {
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
    if (r == 0x01 && value == 5)
      this->open_loop = (this->reg[0x1D] & 0x05) == 0x05;
    const int level = this->reg[1] == 5 ? this->reg[2] : -1;
    if (level != (this->levels.empty() ? -1 : this->levels.back().second))
      this->levels.emplace_back(this->now, level);
    return true;
  }
  uint32_t time() override { return this->now * 1000; }
  void wait(uint32_t us) override { this->now += us / 1000; }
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
  {
    Chip chip(Chip::Has::LINEAR);
    Motor motor(&chip);
    motor.apply();
    motor.waveforms.count = 1;
    using Levels = std::vector<std::pair<uint32_t, int>>;
    motor.play(Motor::CUSTOM);
    expect("a click ends in time, without the main loop", chip.levels == Levels{{0, 255}, {10, 0}, {20, -1}});
    expect("then it is ready for effects", chip.reg[1] == 0 && chip.reg[0x1C] == 0xF5);

    chip.levels.clear();
    const uint32_t start = chip.now;
    motor.waveforms.count = 2;
    motor.waveforms.list[1] = {"", Waveform::Brake::STRONG, 3, {{100, 10}, {0, 60}, {40, 8}}};
    motor.play(Motor::CUSTOM + 1);
    expect("the main loop goes on during a pause", chip.now == start + 20 && (chip.reg[0x1A] & 0x70) == 0x50);
    while (chip.now < start + 150)
      motor.loop(chip.now += 16);
    expect("two clicks", chip.levels == Levels{{start, 255}, {start + 10, 0}, {start + 20, -1}, {start + 70, 102}, {start + 78, 0}, {start + 86, -1}});

    motor.play(Motor::CUSTOM + 1);
    motor.play(1);
    expect("an effect ends the custom vibration", chip.reg[1] == 0 && chip.reg[4] == 1 && chip.reg[0x0C] == 1 &&
                                                      chip.reg[0x1C] == 0xF5 && (chip.reg[0x1A] & 0x70) == 0x30);
    chip.levels.clear();
    motor.play(Motor::CUSTOM + 2);
    expect("a vibration that is not there does nothing", chip.levels.empty());
  }
  {
    Chip chip(Chip::Has::LINEAR);
    Motor motor(&chip);
    motor.settings.drive_time = Motor::drive_time_for(173);
    motor.apply();
    motor.waveforms.count = 1;
    motor.waveforms.list[0] = {"", Waveform::Brake::MANUAL, 2, {{100, 6}, {-100, 5}}};
    motor.play(Motor::CUSTOM);
    using Levels = std::vector<std::pair<uint32_t, int>>;
    expect("pushes back after the click", chip.levels == Levels{{0, 0xFF}, {6, 1}, {11, -1}});
    expect("at the frequency of the motor", chip.reg[0x20] == 59 && chip.open_loop);
    expect("the effects follow the motor again", (chip.reg[0x1D] & 0x05) == 0 && chip.reg[1] == 0);
    chip.reg[0] = 0x60;
    motor.apply();
    chip.levels.clear();
    const uint32_t start = chip.now;
    motor.play(Motor::CUSTOM);
    expect("a DRV2605 cannot push back", !motor.can_push_back() && chip.levels == Levels{{start, 255}, {start + 6, 0}, {start + 12, -1}});
  }
  {
    Chip chip(Chip::Has::ROTATING);
    Motor motor(&chip);
    motor.set_linear(false);
    motor.waveforms.count = 1;
    motor.play(Motor::CUSTOM);
    expect("a rotating motor stops", chip.levels.front().second == 0xFF && chip.levels.back() == std::make_pair(10u, -1));
  }
  return failures != 0;
}
