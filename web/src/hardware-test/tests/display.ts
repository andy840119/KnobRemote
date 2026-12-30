import { t } from "../../common/i18n";
import type { Pattern, Speed } from "../api";
import { $, choices, svg } from "../../common/dom";
import { bigText, C, middleText, pointer, track } from "../../common/drawing";
import { openDebug } from "../../debug";
import { page, send } from "../page";
import type { Test } from "./test";

const PATTERNS: Record<Pattern, { name: string; note: string; color?: string }> = {
  indicator: { name: t("hardware_test.display.patterns.pointer"), note: t("hardware_test.display.patterns.pointer_note") },
  bar_x: { name: t("hardware_test.display.patterns.vertical_bar"), note: t("hardware_test.display.patterns.vertical_bar_note") },
  bar_y: { name: t("hardware_test.display.patterns.horizontal_bar"), note: t("hardware_test.display.patterns.horizontal_bar_note") },
  checker: { name: t("hardware_test.display.patterns.checkerboard"), note: t("hardware_test.display.patterns.checkerboard_note") },
  lines: { name: t("hardware_test.display.patterns.lines"), note: t("hardware_test.display.patterns.lines_note") },
  gradient: { name: t("hardware_test.display.patterns.gradient"), note: t("hardware_test.display.patterns.gradient_note") },
  red: { name: t("hardware_test.colors.red"), note: t("hardware_test.display.patterns.color_note"), color: "#f00" },
  green: { name: t("hardware_test.colors.green"), note: t("hardware_test.display.patterns.color_note"), color: "#0f0" },
  blue: { name: t("hardware_test.colors.blue"), note: t("hardware_test.display.patterns.color_note"), color: "#00f" },
  white: { name: t("hardware_test.colors.white"), note: t("hardware_test.display.patterns.white_note"), color: "#fff" },
  black: { name: t("hardware_test.colors.black"), note: t("hardware_test.display.patterns.black_note"), color: "#000" },
};
const PATTERN_NAMES = Object.fromEntries(Object.entries(PATTERNS).map(([key, { name }]) => [key, name])) as Record<Pattern, string>;
const MOVING: Pattern[] = ["indicator", "bar_x", "bar_y"];
const SPEEDS: Record<Speed, string> = { knob: t("hardware_test.display.speed.knob"), slow: t("hardware_test.display.speed.slow"), normal: t("hardware_test.display.speed.medium"), fast: t("hardware_test.display.speed.fast") };
const LIMITS = { l0: t("hardware_test.display.no_limit"), l30: "30", l20: "20", l10: "10", l5: "5" };  // not only digits, or JavaScript sorts them
const OPTIONS = { show_fps: t("hardware_test.display.options.show_fps"), in_step: t("hardware_test.display.options.wait_for_refresh"), from_bottom: t("hardware_test.display.options.from_bottom"), whole: t("hardware_test.display.options.whole_screen") };
type Option = keyof typeof OPTIONS;

/** Sends only the newest value, because moving the slider gives more of them than the device can take */
const brightness = { wanted: "", sending: false, changedAt: -Infinity };
const slider = () => $<HTMLInputElement>("brightness");
async function sendBrightness() {
  brightness.wanted = slider().value;
  brightness.changedAt = performance.now();
  $("brightness-value").textContent = `${brightness.wanted}%`;
  if (brightness.sending) return;  // the loop below also sends this one
  brightness.sending = true;
  for (let sent = ""; sent !== brightness.wanted;) {
    sent = brightness.wanted;
    await send(`display brightness ${sent}`);
  }
  brightness.sending = false;
}

export const display: Test = {
  name: t("common.screen"),
  picture({ display: d }) {
    if (!d) return [];
    const degrees = (d.place / 1000) * 360, { name, color } = PATTERNS[d.pattern];
    if (d.pattern === "indicator") return [track(), pointer(degrees), bigText(String(Math.round(degrees) % 360))];
    return [color ? svg("circle", { cx: C, cy: C, r: 180, fill: color }) : middleText(name)];
  },
  setup() {
    slider().oninput = sendBrightness;
    $("display-measure").onclick = openDebug;
  },
  draw({ display: d }) {
    if (!d) return;
    choices("patterns", PATTERN_NAMES, d.pattern, (key) => send(`display pattern ${key}`));
    $("pattern-note").textContent = PATTERNS[d.pattern].note;
    $("speed-area").hidden = !MOVING.includes(d.pattern);
    choices("speeds", SPEEDS, d.speed, (key) => send(`display speed ${key}`));
    choices<string>("limits", LIMITS, `l${d.limit}`, (key) => send(`display limit ${key.slice(1)}`));
    // Not right after a change, because the device has to report the new value first
    if (!brightness.sending && performance.now() - brightness.changedAt > 1000) slider().value = String(d.brightness);
    $("brightness-value").textContent = `${slider().value}%`;
    $("display-sending").hidden = d.in_step === undefined;
    choices("display-options", OPTIONS, (Object.keys(OPTIONS) as Option[]).filter((key) => d[key]),
      (key) => send(`display ${key} ${page.state?.display?.[key] ? 0 : 1}`));
  },
};
