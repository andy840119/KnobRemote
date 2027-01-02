// Checks what a supply voltage means, and the calibration with a battery that is made up.
//
//   g++ -std=c++20 -o /tmp/test_battery dev/test_battery.cpp && /tmp/test_battery

#include <cstdio>
#include <initializer_list>

#include "../components/knob_remote/battery.h"
#include "../components/knob_remote/battery_calibration.h"

using esphome::knob_remote::Battery;
using esphome::knob_remote::BatteryCalibration;

int main() {
  int failures = 0;
  auto check = [&](float voltage, Battery::State state, int percent) {
    Battery battery;
    battery.set_voltage(voltage);
    if (battery.state() == state && (percent < 0 || battery.percent() == percent))
      return;
    printf("FAIL %.2f V: state %d, %d %%\n", voltage, static_cast<int>(battery.state()), battery.percent());
    failures++;
  };
  check(NAN, Battery::State::UNKNOWN, 0);
  check(1.0f, Battery::State::IMPLAUSIBLE, -1);
  check(3.2f, Battery::State::BATTERY, 0);
  check(3.87f, Battery::State::BATTERY, 60);
  check(4.2f, Battery::State::BATTERY, 100);
  check(4.7f, Battery::State::USB, -1);
  check(7.7f, Battery::State::IMPLAUSIBLE, -1);
  // A battery that is empty at 3.5 V and full at 4.1 V
  auto check_range = [&](float voltage, int percent) {
    Battery battery;
    battery.set_default_range({3.5f, 4.1f});
    battery.set_voltage(voltage);
    if (battery.percent() == percent)
      return;
    printf("FAIL %.2f V in another range: %d %%\n", voltage, battery.percent());
    failures++;
  };
  check_range(3.4f, 0);
  check_range(3.5f, 0);
  check_range(3.5f + (3.87f - 3.30f) / 0.88f * 0.6f, 60);
  check_range(4.1f, 100);
  check_range(4.2f, 100);

  // ---- Calibration, with a reading every second
  using State = BatteryCalibration::State;
  auto expect = [&](const char *name, bool ok) {
    if (!ok)
      printf("FAIL %s\n", name);
    failures += !ok;
  };
  const Battery::Range range{3.30f, 4.13f};
  // A battery that loses half of its range in the first fifth of the time, and then stays nearly the same until the end
  auto voltage_at = [](float part) {
    return part < 0.2f ? 4.13f - part * 2 : part < 0.9f ? 3.73f - (part - 0.2f) * 0.1f : 3.66f - (part - 0.9f) * 3.6f;
  };
  // Short, and so long that samples have to be put together several times
  for (const int duration : {3000, 20000, 200000}) {
    BatteryCalibration calibration;
    Battery battery;
    battery.set_default_range(range);
    uint32_t now = UINT32_MAX - 100000;  // the clock starts again meanwhile
    auto read = [&](float voltage) {
      battery.set_voltage(voltage);
      calibration.add(battery, now += 1000);
    };
    calibration.start(range, now);
    for (int i = 0; i < 100; i++)
      read(4.6f);
    expect("waits while USB is plugged in", calibration.state() == State::CHARGING && calibration.seconds() == 100);
    for (int i = 0; i < 2 * duration && calibration.is_running(); i++) {
      const bool is_busy = i % 500 == 250;  // for a moment it needs much more power
      read(voltage_at(static_cast<float>(i) / duration) + (i % 2 ? 0.004f : -0.004f) - (is_busy ? 0.3f : 0));
      if (i == 1000)
        read(NAN);
    }
    expect("ends when the battery is empty", calibration.state() == State::DONE);
    expect("does not go far below the end", battery.voltage() > range.empty - 0.05f);
    const Battery::Curve &curve = calibration.curve();
    expect("the time from full to empty", std::abs(static_cast<int>(curve.seconds) - duration) < duration / 50 + 15);
    battery.set_curve(curve);
    for (float part = 0.02f; part < 1; part += 0.02f) {
      battery.set_voltage(voltage_at(part));
      const int want = std::lround(100 - part * 100);
      if (std::abs(battery.percent() - want) <= 4)
        continue;
      printf("FAIL calibrated with %d s: %d %% instead of %d %%\n", duration, battery.percent(), want);
      failures++;
    }
    battery.set_voltage(3.2f);
    expect("calibrated, empty", battery.percent() == 0);
    battery.set_curve({});
    battery.set_voltage(3.87f);
    expect("without the calibration", battery.percent() > 55 && battery.percent() < 70);
  }
  auto check_end = [&](const char *name, State state, auto voltage_of) {
    BatteryCalibration calibration;
    Battery battery;
    calibration.start(range, 0);
    for (int i = 0; i < 400; i++) {
      battery.set_voltage(voltage_of(i));
      calibration.add(battery, i * 1000);
    }
    expect(name, calibration.state() == state);
  };
  check_end("a battery that is not full", State::NOT_FULL, [](int) { return 3.9f; });
  check_end("an empty battery", State::NOT_FULL, [](int) { return 3.2f; });
  check_end("USB comes back", State::USB, [](int i) { return i < 200 ? 4.1f : 4.6f; });
  check_end("a single wrong reading", State::DISCHARGING, [](int i) { return i == 200 ? 4.6f : 4.1f; });
  check_end("it is empty for a moment", State::DISCHARGING, [](int i) { return i >= 200 && i < 205 ? 3.2f : 4.1f; });
  int last = 0;
  for (float voltage = 3.0f; voltage < 4.3f; voltage += 0.005f) {
    Battery battery;
    battery.set_voltage(voltage);
    if (battery.percent() < last) {
      printf("FAIL the charge falls at %.2f V\n", voltage);
      failures++;
    }
    last = battery.percent();
  }
  printf("%d failures\n", failures);
  return failures != 0;
}
