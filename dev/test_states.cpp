// Tests of moment.h and states.cpp, without a device:
//   python components/knob_remote/build_texts.py > /tmp/knob_remote_texts.h
//   g++ -std=c++20 -Wall -I/tmp -o /tmp/test_states dev/test_states.cpp && /tmp/test_states
#include "../components/knob_remote/moment.h"
#include "../components/knob_remote/states.cpp"

#include <iostream>

using namespace esphome::knob_remote;

static int failed = 0;
template<typename A, typename B> static void check(const char *name, const A &got, const B &want) {
  if (got == want)
    return;
  std::cout << "FAIL " << name << ": got " << got << ", want " << want << "\n";
  failed++;
}

int main() {
  // Lists as Python prints them
  auto join = [](const std::string &text) {
    std::string all;
    for (const auto &item : parse_list(text))
      all += item + "|";
    return all;
  };
  check("list", join("['關閉', '冷氣', \"it's\", 'a, b', 'say \\'hi\\'']"), "關閉|冷氣|it's|a, b|say 'hi'|");
  check("enum", join("[<HVACMode.OFF: 'off'>, <HVACMode.HEAT_COOL: 'heat_cool'>]"), "off|heat_cool|");
  check("escapes", join("['\\u51b7\\x41', 'back\\\\slash']"), "冷A|back\\slash|");
  check("no list", join("None"), "");
  check("empty list", join("[]"), "");

  // Dates
  ParsedMoment date, time, both, zoned, wrong;
  check("date", date.parse("2026-12-31") && date.has_date && !date.has_time, true);
  check("date again", date.moment.date(), "2026-12-31");
  check("time", time.parse("07:45:12") && time.has_time && !time.has_date, true);
  check("time again", time.moment.time(), "07:45:00");
  check("both", both.parse("2026-12-31 07:45:00") && both.has_date && both.has_time && !both.has_zone, true);
  check("zone", zoned.parse("2026-12-31T07:45:30.123456+08:00") && zoned.has_zone, true);
  check("epoch", zoned.epoch, 1798674330);
  check("unknown", wrong.parse("unknown"), false);
  check("month 13", wrong.parse("2026-13-01"), false);

  Moment moment = date.moment;
  check("the end of the month", moment.step(Moment::DAY, 1), false);
  check("a shorter month", moment.step(Moment::MONTH, -10) ? moment.date() : "", "2026-02-28");
  moment.step(Moment::HOUR, -1);
  moment.step(Moment::MINUTE, 61);
  check("the time starts again", moment.time(), "23:01:00");
  check("and changes no other number", moment.date(), "2026-02-28");
  moment.step(Moment::YEAR, 2);
  check("leap year", moment.range(Moment::DAY).last, 29);
  check("years on the ring", moment.range(Moment::YEAR).first, 2020);

  // States
  check("window", translate_state("binary_sensor", "window", "on"), "開啟");
  check("no class", translate_state("binary_sensor", "", "off"), "關閉");
  check("door is not garage_door", state_icon("binary_sensor", "garage_door", "on"), std::string("garage-open-variant"));
  check("tracker", translate_state("device_tracker", "", "not_home"), "不在家");
  check("own text", translate_state("sensor", "", "home"), "home");
  check("option", translate_option("cool"), "冷氣");
  language = Language::ENGLISH;
  check("english", translate_state("weather", "", "rainy"), "Rain");
  check("ago", time_ago(3 * 60 + 5, false), "3 min ago");
  check("round", round_text("26.549", 1), "26.5");
  check("round nothing", round_text("open", 1), "open");
  check("round off", round_text("26.549", -1), "26.549");

  std::cout << (failed ? "failed\n" : "All passed\n");
  return failed != 0;
}
