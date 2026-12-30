import { t } from "../../common/i18n";
import type { Pattern, Speed } from "../api";
import { $, choices, svg } from "../../common/dom";
import { bigText, C, middleText, pointer, track } from "../../common/drawing";
import { openDebug } from "../../debug";
import { page, send } from "../page";
import type { Test } from "./test";

const PATTERNS: Record<Pattern, { name: string; note: string; color?: string }> = {
  indicator: { name: t("轉動的指標"), note: t("和旋鈕畫面相同的指標和數字。看指標的邊緣有沒有閃爍的線條。") },
  bar_x: { name: t("直條左右移動"), note: t("直條應該一直是完整的一條。中間錯開就是撕裂。") },
  bar_y: { name: t("橫條上下移動"), note: t("橫條的高度應該不變，上下邊緣不該閃爍。") },
  checker: { name: t("棋盤格"), note: t("每一格應該一樣大，邊緣清楚。") },
  lines: { name: t("細線"), note: t("上半是橫線，下半是直線，每條 1 px。不該有缺線、雜點或跳動。") },
  gradient: { name: t("漸層"), note: t("由上到下是紅、綠、藍、灰，由暗到亮。有一點階梯是正常的，因為螢幕是 16 位元色。") },
  red: { name: t("紅色"), note: t("找顏色不對的點。"), color: "#f00" },
  green: { name: t("綠色"), note: t("找顏色不對的點。"), color: "#0f0" },
  blue: { name: t("藍色"), note: t("找顏色不對的點。"), color: "#00f" },
  white: { name: t("白色"), note: t("找暗點，並看亮度是否均勻。"), color: "#fff" },
  black: { name: t("黑色"), note: t("找亮點，並看邊緣是否漏光。"), color: "#000" },
};
const PATTERN_NAMES = Object.fromEntries(Object.entries(PATTERNS).map(([key, { name }]) => [key, name])) as Record<Pattern, string>;
const MOVING: Pattern[] = ["indicator", "bar_x", "bar_y"];
const SPEEDS: Record<Speed, string> = { knob: t("跟著旋鈕"), slow: t("慢"), normal: t("中"), fast: t("快") };
const LIMITS = { l0: t("不限制"), l30: "30", l20: "20", l10: "10", l5: "5" };  // not only digits, or JavaScript sorts them
const OPTIONS = { show_fps: t("在裝置上顯示 fps"), in_step: t("等螢幕的更新訊號"), from_bottom: t("從下往上送"), whole: t("每次重畫整個畫面") };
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
  name: t("螢幕"),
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
