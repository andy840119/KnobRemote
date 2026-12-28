// The examples to choose from, and the names of the parts. The names are the ones in design/device/ui-library/.
import type { Button, Command, Lines, LibraryEvent, Middle, MiddleColor, Panel, Ring, Ux, Values } from "./api";

export const RINGS: Record<Ring, string> = {
  none: "沒有", level: "ring-level", progress: "ring-progress", spectrum: "ring-spectrum", spin_direction: "ring-spin-direction",
  trigger: "ring-trigger", alert: "ring-alert", waiting: "ring-waiting", page: "ring-page",
  progress_whole: "ring-progress（一整圈）", rotation: "ring-rotation", meters: "ring-meters", lights: "ring-lights",
};
export const MIDDLES: Record<Middle, string> = {
  none: "沒有", value: "middle-value", icon: "middle-icon", switch: "middle-icon（開關）", plus_minus: "middle-icon（− 和 ＋）", status: "middle-status",
  reading: "middle-reading",
};
export const BUTTONS: Record<Button, string> = { none: "沒有", text: "ring-bottom-button", icon: "ring-bottom-button（播放、暫停）" };

export const UX: Record<Ux, string> = { normal: "一般操作", knob: "Knob UX" };
export const UX_HOW: Record<Ux, string> = {
  normal: "轉動調整主要的控制項，點控制項會改變它。",
  knob: "轉動移動白框，點任何地方都會改變白框裡的控制項。",
};

export const OVERLAY_LINES: Record<Lines, string> = { none: "沒有線", thin: "細線（2 px）", thick: "粗線（6 px）" };
export const PANEL_LINES: Record<Lines, string> = { none: "沒有線，深淺交錯", thin: "細線（2 px）", thick: "粗線（6 到 8 px）" };
export const MIDDLE_COLORS: Record<MiddleColor, string> = { black: "黑色", fixed: "淡底色（15%）", by_value: "隨亮度變（8% 到 40%）" };

export interface Example {
  name: string;
  /** What the knob and the touches do */
  try: string;
  values: Command & Partial<Values>;
}
const overlay = (name: string, how: string, values: Partial<Values>): Example =>
  ({ name, try: how, values: { panel: "none", check: false, on: false, ...values } });
const panel = (name: string, key: Panel): Example =>
  ({ name, try: "點下方按鈕換下一個範例。", values: { panel: key } });

export type Kind = "overlay" | "panel";
export const KINDS: Record<Kind, string> = { overlay: "全螢幕 UI", panel: "Panel" };
export const kindOf = (now: Values): Kind => (now.panel === "none" ? "overlay" : "panel");

export const EXAMPLES: Record<Kind, Record<string, Example>> = {
  overlay: {
    slider: overlay("Slider", "轉動調整數值，轉過頭時指標會閃紅色。按 OK 會關閉，再重新打開。",
      { ring: "level", middle: "value", button: "text", hue: 45, level: 60, text: "亮度", icon: "lightbulb" }),
    apply: overlay("Slider，需要套用", "轉動後右下角出現勾，點中間才套用。按返回會放棄。",
      { ring: "level", middle: "value", button: "text", check: true, hue: 200, level: 50, text: "音量", icon: "speaker" }),
    temperature: overlay("色溫", "轉動從暖光調到冷光，中間的底色跟著變。",
      { ring: "spectrum", middle: "value", button: "text", hue: 45, level: 40, text: "色溫", icon: "thermometer" }),
    plus_minus: overlay("Plus / Minus Slider", "每轉一格，該方向的外圈和符號會閃一下。",
      { ring: "spin_direction", middle: "plus_minus", button: "text", hue: 45, text: "亮度", icon: "brightness-6" }),
    button: overlay("Button", "轉動一格就執行，外圈亮一下後淡出。",
      { ring: "trigger", middle: "icon", button: "none", hue: 280, text: "電影模式", icon: "movie-open" }),
    switch: overlay("Switch", "往右轉開啟，往左轉關閉，也可以點中間。",
      { ring: "trigger", middle: "switch", button: "none", hue: 45, text: "臥室燈", icon: "lightbulb" }),
    countdown: overlay("倒數計時", "按下方按鈕開始或暫停，外圈每秒縮短。這時轉動沒有作用。",
      { ring: "progress", middle: "value", button: "icon", hue: 200, level: 100, text: "倒數計時", icon: "timer-outline" }),
    time_is_up: overlay("時間到", "外圈一起閃爍。點中間會關閉，再重新打開。",
      { ring: "alert", middle: "status", button: "none", hue: 0, text: "時間到", icon: "bell-ring" }),
    connecting: overlay("連線中", "外圈一直繞，轉動和點選沒有作用。",
      { ring: "waiting", middle: "status", button: "none", hue: 210, text: "連線中", icon: "wifi-sync" }),
    rotation: overlay("旋鈕位置", "指標跟著旋鈕轉一整圈，下面是往左和往右各轉了幾格。",
      { ring: "rotation", middle: "reading", button: "none", hue: 210, text: "旋鈕" }),
    battery: overlay("電量", "外圈從上方開始，一整圈是 100%。用下面的數值調整。",
      { ring: "progress_whole", middle: "reading", button: "none", hue: 210, level: 60, text: "電池" }),
    meters: overlay("左右音量", "左右都從下往上增加。轉動調整左邊，右邊是它的 70%。",
      { ring: "meters", middle: "reading", button: "none", hue: 210, level: 60, text: "麥克風" }),
    lights: overlay("燈環", "轉動移動亮著的燈。",
      { ring: "lights", middle: "reading", button: "none", hue: 210, text: "燈環" }),
  },
  panel: {
    few: panel("少量控制項", "few"),
    many: panel("很多控制項", "many"),
    colors: panel("多種顏色", "colors"),
    center: panel("中間是數值", "center"),
  },
};

/** The example that is shown now, or undefined when its parts were changed */
export function currentExample(now: Values): [key: string, example: Example] | undefined {
  const parts = ["ring", "middle", "button", "check"] as const;
  return Object.values(EXAMPLES).flatMap((group) => Object.entries(group)).find(([, { values }]) =>
    values.panel === now.panel && (now.panel !== "none" || parts.every((part) => values[part] === now[part])));
}

export function partNames(now: Values): string[] {
  if (now.panel !== "none") return ["panel-layout", "panel-segment", "panel-center", "ring-bottom-button", "ring-page"];
  return ["container-overlay", now.ring !== "none" && RINGS[now.ring], now.middle !== "none" && MIDDLES[now.middle],
    now.button !== "none" && BUTTONS[now.button], now.check && "middle-check"].filter((name) => name !== false);
}

const DETAILS: Record<string, string> = { left: "往左", right: "往右", up: "往上", down: "往下", middle: "中間", button: "按鈕", outside: "外圈", on: "開啟", off: "關閉" };
export function describe([, , kind, detail, value]: LibraryEvent): string {
  const where = DETAILS[detail] ?? detail;
  switch (kind) {
    case "turn": return `轉動  ${where} ${value} 格`;
    case "tap": return detail === "item" ? `點選  第 ${value + 1} 個控制項` : `點選  ${where}`;
    case "limit": return `到底  ${where}`;
    case "apply": return `套用  ${value}%`;
    case "switch": return `切換  ${where}`;
    case "run": return "執行";
    case "time_is_up": return "時間到";
    case "hold": return "按住";
    case "hold_release": return "放開";
    case "swipe": return `滑動  ${where}`;
    case "press_swipe": return `按住後滑動  ${where}`;
    default: return kind;
  }
}
