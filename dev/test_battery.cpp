// Checks what a supply voltage means.
//
//   g++ -std=c++20 -o /tmp/test_battery dev/test_battery.cpp && /tmp/test_battery

#include <cstdio>
#include <initializer_list>

#include "../components/knob_remote/battery.h"

using esphome::knob_remote::Battery;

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
  {
    // The range of the user wins, until it is taken back
    Battery battery;
    battery.set_default_range({3.5f, 4.1f});
    battery.set_voltage(4.1f);
    battery.set_range({3.3f, 4.3f});
    const int own = battery.percent();
    battery.set_range(battery.default_range());
    if (own >= 100 || battery.percent() != 100) {
      printf("FAIL the range of the user: %d %%, then %d %%\n", own, battery.percent());
      failures++;
    }
  }
  // What it has had so far, without a single reading from between USB and the battery
  auto check_seen = [&](const char *name, std::initializer_list<float> voltages, int lowest, int highest) {
    Battery battery;
    for (const float voltage : voltages)
      battery.set_voltage(voltage);
    if (battery.seen().lowest_mv == lowest && battery.seen().highest_mv == highest)
      return;
    printf("FAIL %s: %d to %d mV\n", name, battery.seen().lowest_mv, battery.seen().highest_mv);
    failures++;
  };
  check_seen("one reading", {3.9f}, 0, 0);
  check_seen("plugged out and in", {4.7f, 4.35f, 4.1f, 4.09f, 3.6f, 3.6f, 3.0f, 4.7f}, 3600, 4100);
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
