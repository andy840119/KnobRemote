// The examples to choose from, and the names of the parts. The names are the ones in design/device/ui-library/.
import { t } from "../common/i18n";
import type { Button, Command, LibraryEvent, Middle, Ring, Ux, Values, View } from "./api";

export const RINGS: Record<Ring, string> = {
  none: t("沒有"), level: "ring-level", progress: "ring-progress", spectrum: "ring-spectrum", spin_direction: "ring-spin-direction",
  trigger: "ring-trigger", alert: "ring-alert", waiting: "ring-waiting", page: "ring-page",
  progress_whole: t("ring-progress（一整圈）"), rotation: "ring-rotation", meters: "ring-meters", lights: "ring-lights", hues: t("ring-spectrum（色相）"),
  ticks: "ring-ticks",
};
export const MIDDLES: Record<Middle, string> = {
  none: t("沒有"), value: "middle-value", icon: "middle-icon", switch: t("middle-icon（開關）"), plus_minus: t("middle-icon（− 和 ＋）"), status: "middle-status",
  reading: "middle-reading", color: "middle-color", options: t("middle-options（少量）"), options_many: t("middle-options（很多）"),
  date: t("middle-fields（日期）"), time: t("middle-fields（時間）"), datetime: t("middle-fields（日期時間）"),
};
export const BUTTONS: Record<Button, string> = { none: t("沒有"), text: "ring-bottom-button", icon: t("ring-bottom-button（播放、暫停）") };

export const UX: Record<Ux, string> = { normal: t("一般操作"), knob: "Knob UX" };
export const UX_HOW: Record<Ux, string> = {
  normal: t("轉動調整主要的控制項，點控制項會改變它。"),
  knob: t("轉動或慢慢拖動會移動白框，點任何地方都會改變白框裡的控制項。快速滑過會換 panel。"),
};

export interface Example {
  name: string;
  /** What the knob and the touches do */
  try: string;
  values: Command & Partial<Values>;
}
const overlay = (name: string, how: string, values: Partial<Values>): Example =>
  ({ name, try: how, values: { view: "overlay", check: false, on: false, ...values } });
const view = (name: string, how: string, key: View, values: Partial<Values> = {}): Example =>
  ({ name, try: how, values: { view: key, ...values } });
const panel = (name: string, key: View) => view(name, t("左右拖動或點下方按鈕換 panel。"), key);

export type Kind = "overlay" | "panel" | "home";
export const KINDS: Record<Kind, string> = { overlay: t("全螢幕 UI"), panel: "Panel", home: t("主畫面") };
export const kindOf = ({ view }: Values): Kind =>
  view === "overlay" ? "overlay" : view === "home" || view === "shade" ? "home" : "panel";
/** Only the controls of a panel are operated in two ways */
export const isPanel = ({ view }: Values) => ["few", "many", "colors", "center"].includes(view);

export const EXAMPLES: Record<Kind, Record<string, Example>> = {
  overlay: {
    slider: overlay("Slider", t("轉動調整數值，轉過頭時指標會閃紅色。按 OK 會關閉，再重新打開。"),
      { ring: "level", middle: "value", button: "text", hue: 45, level: 60, text: t("亮度"), icon: "lightbulb" }),
    apply: overlay(t("Slider，需要套用"), t("轉動後右下角出現勾，點中間才套用。按返回會放棄。"),
      { ring: "level", middle: "value", button: "text", check: true, hue: 200, level: 50, text: t("音量"), icon: "speaker" }),
    temperature: overlay(t("色溫"), t("轉動從暖光調到冷光，中間顯示色溫。"),
      { ring: "spectrum", middle: "value", button: "text", hue: 45, level: 40, text: t("色溫"), icon: "thermometer" }),
    plus_minus: overlay("Plus / Minus Slider", t("每轉一格，該方向的外圈和符號會閃一下。"),
      { ring: "spin_direction", middle: "plus_minus", button: "text", hue: 45, text: t("亮度"), icon: "brightness-6" }),
    button: overlay("Button", t("轉動一格就執行，外圈亮一下後淡出。"),
      { ring: "trigger", middle: "icon", button: "none", hue: 280, text: t("電影模式"), icon: "movie-open" }),
    switch: overlay("Switch", t("往右轉開啟，往左轉關閉，也可以點中間。"),
      { ring: "trigger", middle: "switch", button: "none", hue: 45, text: t("臥室燈"), icon: "lightbulb" }),
    options: overlay(t("Select，少量選項"), t("轉動或上下拖動換選項。到底時刻度會閃紅色。"),
      { ring: "page", middle: "options", button: "text", hue: 200 }),
    options_many: overlay(t("Select，很多選項"), t("和少量選項相同，外圈一次最多顯示 10 個刻度，會跟著捲動。"),
      { ring: "page", middle: "options_many", button: "text", hue: 200 }),
    color: overlay("Color", t("轉動換顏色，右下角出現勾，點中間才套用。"),
      { ring: "hues", middle: "color", button: "text", check: true, level: 60, text: t("燈光顏色"), icon: "palette" }),
    date: overlay("Date", t("點年、月或日選擇要改的數字，再轉動。年可以一直轉。點數字以外的中間會套用。"),
      { ring: "ticks", middle: "date", button: "text", check: true, hue: 145, text: t("日期") }),
    time: overlay("Time", t("點時或分選擇要改的數字，再轉動。轉到底會從頭開始。點數字以外的中間會套用。"),
      { ring: "ticks", middle: "time", button: "text", check: true, hue: 145, text: t("時間") }),
    datetime: overlay("Datetime", t("點其中一個數字，再轉動。點數字以外的中間會套用。"),
      { ring: "ticks", middle: "datetime", button: "text", check: true, hue: 145, text: t("日期時間") }),
    countdown: overlay(t("倒數計時"), t("按下方按鈕開始或暫停，外圈每秒縮短。這時轉動沒有作用。"),
      { ring: "progress", middle: "value", button: "icon", hue: 200, level: 100, text: t("倒數計時"), icon: "timer-outline" }),
    time_is_up: overlay(t("時間到"), t("外圈一起閃爍。點中間會關閉，再重新打開。"),
      { ring: "alert", middle: "status", button: "none", hue: 0, text: t("時間到"), icon: "bell-ring" }),
    connecting: overlay(t("連線中"), t("外圈一直繞，轉動和點選沒有作用。"),
      { ring: "waiting", middle: "status", button: "none", hue: 210, text: t("連線中"), icon: "wifi-sync" }),
    rotation: overlay(t("旋鈕位置"), t("指標跟著旋鈕轉一整圈，下面是往左和往右各轉了幾格。"),
      { ring: "rotation", middle: "reading", button: "none", hue: 210, text: t("旋鈕") }),
    battery: overlay(t("電量"), t("外圈從上方開始，一整圈是 100%。用下面的數值調整。"),
      { ring: "progress_whole", middle: "reading", button: "none", hue: 210, level: 60, text: t("電池") }),
    meters: overlay(t("左右音量"), t("左右都從下往上增加。轉動調整左邊，右邊是它的 70%。"),
      { ring: "meters", middle: "reading", button: "none", hue: 210, level: 60, text: t("麥克風") }),
    lights: overlay(t("燈環"), t("轉動移動亮著的燈。"),
      { ring: "lights", middle: "reading", button: "none", hue: 210, text: t("燈環") }),
  },
  panel: {
    few: panel(t("少量控制項"), "few"),
    many: panel(t("很多控制項"), "many"),
    colors: panel(t("多種顏色"), "colors"),
    center: panel(t("中間是數值"), "center"),
    card: view(t("唯讀的數值"), t("蓋在 panel 上的卡片，轉動沒有作用。點卡片外面會關閉，再重新打開。"), "card",
      { hue: 200, level: 45, text: t("濕度"), icon: "water-percent" }),
    card_text: view(t("唯讀的文字"), t("蓋在 panel 上的卡片，轉動沒有作用。點卡片外面會關閉，再重新打開。"), "card_text",
      { hue: 200, text: t("洗衣機"), icon: "power-plug" }),
    weather: view(t("天氣"), t("轉動或左右拖動換一天。點卡片外面會關閉，再重新打開。"), "weather"),
  },
  home: {
    home: view("Home", t("轉動或左右拖動換卡片，往下拖動打開下拉欄。色相只會改變第一張卡片。"), "home", { hue: 45 }),
    shade: view(t("下拉欄"), t("轉動、左右拖動或點左右的圖示換項目，點「聲音」會開關。往上拖動，或點下方變暗的地方會關閉。"), "shade",
      { level: 70, on: false }),
  },
};

/** The example that is shown now, or undefined when its parts were changed */
export function currentExample(now: Values): [key: string, example: Example] | undefined {
  const parts = ["ring", "middle", "button", "check"] as const;
  return Object.values(EXAMPLES).flatMap((group) => Object.entries(group)).find(([, { values }]) =>
    values.view === now.view && (now.view !== "overlay" || parts.every((part) => values[part] === now[part])));
}

export function partNames(now: Values): string[] {
  if (isPanel(now)) return ["panel-layout", "panel-segment", "panel-center", "ring-bottom-button", "ring-page"];
  if (now.view === "weather") return ["container-card", "carousel-slide", "middle-reading", "ring-page"];
  if (now.view === "home") return ["container-info-card", "carousel-slide", "ring-page"];
  if (now.view === "shade") return ["container-shade", "middle-options", "ring-page", "indicator-battery"];
  if (now.view !== "overlay") return ["container-card", "middle-reading"];
  return ["container-overlay", now.ring !== "none" && RINGS[now.ring], now.middle !== "none" && MIDDLES[now.middle],
    now.button !== "none" && BUTTONS[now.button], now.check && "middle-check"].filter((name) => name !== false);
}

const DETAILS: Record<string, string> = { left: t("往左"), right: t("往右"), up: t("往上"), down: t("往下"), middle: t("中間"), button: t("按鈕"), outside: t("外面"), on: t("開啟"), off: t("關閉") };
export function describe([, , kind, detail, value]: LibraryEvent): string {
  const where = DETAILS[detail] ?? detail;
  switch (kind) {
    case "turn": return t`轉動  ${where} ${value} 格`;
    case "tap":
      if (detail === "item") return t`點選  第 ${value + 1} 個`;
      if (detail === "field") return t`點選  ${[t("年"), t("月"), t("日"), t("時"), t("分")][value]}`;
      return t`點選  ${where}`;
    case "limit": return t`到底  ${where}`;
    case "apply": return value < 0 ? t("套用") : t`套用  ${value}%`;
    case "switch": return t`切換  ${where}`;
    case "run": return t("執行");
    case "time_is_up": return t("時間到");
    case "hold": return t("按住");
    case "hold_release": return t("放開");
    case "swipe": return t`滑動  ${where}`;
    case "press_swipe": return t`慢慢拖動  ${where}`;
    case "drag": return t`拖動  ${where}${value ? "" : t("，回到原位")}`;
    default: return kind;
  }
}
