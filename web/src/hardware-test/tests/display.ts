import { hasSending, type Display, type Pattern, type Speed } from "../api";
import { $, choices, svg, tableRow } from "../../common/dom";
import { bigText, C, middleText, pointer, track } from "../../common/drawing";
import { page, send } from "../page";
import type { Test } from "./test";

const PATTERNS: Record<Pattern, { name: string; note: string; color?: string }> = {
  indicator: { name: "轉動的指標", note: "和旋鈕畫面相同的指標和數字。看指標的邊緣有沒有閃爍的線條。" },
  bar_x: { name: "直條左右移動", note: "直條應該一直是完整的一條。中間錯開就是撕裂。" },
  bar_y: { name: "橫條上下移動", note: "橫條的高度應該不變，上下邊緣不該閃爍。" },
  checker: { name: "棋盤格", note: "每一格應該一樣大，邊緣清楚。" },
  lines: { name: "細線", note: "上半是橫線，下半是直線，每條 1 px。不該有缺線、雜點或跳動。" },
  gradient: { name: "漸層", note: "由上到下是紅、綠、藍、灰，由暗到亮。有一點階梯是正常的，因為螢幕是 16 位元色。" },
  red: { name: "紅色", note: "找顏色不對的點。", color: "#f00" },
  green: { name: "綠色", note: "找顏色不對的點。", color: "#0f0" },
  blue: { name: "藍色", note: "找顏色不對的點。", color: "#00f" },
  white: { name: "白色", note: "找暗點，並看亮度是否均勻。", color: "#fff" },
  black: { name: "黑色", note: "找亮點，並看邊緣是否漏光。", color: "#000" },
};
const PATTERN_NAMES = Object.fromEntries(Object.entries(PATTERNS).map(([key, { name }]) => [key, name])) as Record<Pattern, string>;
const MOVING: Pattern[] = ["indicator", "bar_x", "bar_y"];
const SPEEDS: Record<Speed, string> = { knob: "跟著旋鈕", slow: "慢", normal: "中", fast: "快" };
const LIMITS = { l0: "不限制", l30: "30", l20: "20", l10: "10", l5: "5" };  // not only digits, or JavaScript sorts them
const OPTIONS = { show_fps: "在裝置上顯示 fps", in_step: "等螢幕的更新訊號", from_bottom: "從下往上送", whole: "每次重畫整個畫面" };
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

function drawSending(d: Display) {
  $("sending").hidden = !hasSending(d);
  if (!hasSending(d)) return;
  choices("display-options", OPTIONS, (Object.keys(OPTIONS) as Option[]).filter((key) => d[key]),
    (key) => send(`display ${key} ${page.state?.display?.[key] ? 0 : 1}`));
  const percent = d.pictures ? ` (${(d.torn / d.pictures * 100).toFixed(1)}%)` : "";
  const ms = (us: number) => `${(us / 1000).toFixed(1)} ms`, average = d.average_us;
  $("display-numbers").replaceChildren(...[
    ["螢幕更新", d.refresh_us ? `每 ${(d.refresh_us / 1000).toFixed(1)} ms` : "沒有更新訊號"],
    ["目前 fps（每秒送出的畫面）", d.fps],
    ["每張平均：繪製", ms(average.draw)],
    ["每張平均：等螢幕更新", ms(average.wait)],
    ["每張平均：傳送", ms(average.send)],
    ["每張平均：其他", ms(average.other)],
    ["送一張最久", ms(d.longest_us)],
    ["可能撕裂的畫面", d.refresh_us ? `${d.torn} / ${d.pictures}${percent}` : "無法推算"],
  ].map(tableRow));
}

export const display: Test = {
  name: "螢幕",
  picture({ display: d }) {
    if (!d) return [];
    const degrees = (d.place / 1000) * 360, { name, color } = PATTERNS[d.pattern];
    if (d.pattern === "indicator") return [track(), pointer(degrees), bigText(String(Math.round(degrees) % 360))];
    return [color ? svg("circle", { cx: C, cy: C, r: 180, fill: color }) : middleText(name)];
  },
  setup() {
    slider().oninput = sendBrightness;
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
    drawSending(d);
  },
};
