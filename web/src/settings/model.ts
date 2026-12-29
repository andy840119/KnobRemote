// The settings of a device. Objects and rules: spec/model/.

/** 0 to 360, -1 for no colour, or null for the one of the page or of all pages */
export type Hue = number | null;
export type Property = "brightness" | "color_temp" | "temperature" | "percentage" | "position" | "value" | "saturation";
export type Source = "option" | "hvac_mode" | "fan_mode" | "swing_mode" | "preset_mode" | "mode" | "effect" | "source";

export interface Place {
  angle: number;
  width: number;
}
export interface Layout extends Place {
  type: "border" | "center";
}
export interface Action {
  name: string;
  entity: string;
  data: Record<string, string>;
}
interface Base {
  id: string;
  name: string;
  icon: string;
  hue: Hue;
  layout: Layout;
  /** On a panel. Not set: depends on the type */
  show?: "name" | "state";
  /** The control group that it belongs to */
  group?: string;
}
export interface Slider extends Base {
  type: "slider";
  entity: string;
  property: Property;
  min: number;
  max: number;
  step: number;
  unit: string;
  immediate: boolean;
}
export interface Switch extends Base { type: "switch"; entity: string }
export interface Button extends Base { type: "button"; action: Action }
export interface PlusMinus extends Base { type: "plus_minus"; up: Action; down: Action }
export interface Select extends Base { type: "select"; entity: string; source: Source; immediate: boolean }
export interface TextSelect extends Base { type: "text_select"; entity: string; options: string[]; immediate: boolean }
export interface Color extends Base { type: "color"; entity: string; immediate: boolean }
export interface DateTime extends Base { type: "date" | "time" | "datetime"; entity: string }
/** Can only be read */
export interface Reading extends Base {
  type: "sensor" | "binary_sensor" | "event" | "device_tracker" | "weather";
  entity: string;
  /** Sensor: empty for the one of Home Assistant */
  unit?: string;
  /** Sensor: shown instead of the state */
  attribute?: string;
  /** Sensor: null for all that Home Assistant sends */
  decimals?: number | null;
}
export type Control = Slider | Switch | Button | PlusMinus | Select | TextSelect | Color | DateTime | Reading;
export type ControlType = Control["type"];

export interface Panel {
  id: string;
  name: string;
  controls: Control[];
  groups?: Group[];
}
/** Controls for one appliance. They are among the controls of the panel, one after the other. Only the page knows groups, the device does not. */
export interface Group {
  id: string;
  kind: GroupKind;
  entity: string;
}
export type GroupKind = "lights" | "climate";
export interface InfoItem {
  id: string;
  type: "icon" | "text" | "value";
  /** The middle, in px of the 360 x 360 design canvas */
  x: number;
  y: number;
  /** Text breaks into lines while there is room. An icon only has a size. */
  width: number;
  height: number;
  size: number;
  hue: Hue;
  icon: string;
  text: string;
  entity: string;
  /** Shown instead of the state */
  attribute: string;
  unit: string;
  decimals: number | null;
}
export interface Page {
  id: string;
  name: string;
  hue: Hue;
  info_control: string | null;
  /** A control that is only on the info card */
  info_own?: Control | null;
  /** What the info card shows. Not set: the device places the state of its control. */
  info_items?: InfoItem[] | null;
  panels: Panel[];
}
export interface Config {
  version: number;
  system: { ux: string; brightness: number; screen_timeout: number; vibration: boolean };
  theme: { hue: Hue };
  pages: Page[];
}

export const TYPES: Record<ControlType, string> = {
  slider: "Slider", switch: "Switch", button: "Button", plus_minus: "Plus / Minus Slider",
  select: "Select", text_select: "Text-select", color: "Color", date: "Date", time: "Time", datetime: "Datetime",
  sensor: "Sensor", binary_sensor: "Binary Sensor", event: "Event", device_tracker: "Device tracker", weather: "Weather",
};
export const READ_ONLY: ControlType[] = ["sensor", "binary_sensor", "event", "device_tracker", "weather"];
export const isReadOnly = (c: Control): c is Reading => READ_ONLY.includes(c.type);
/** The knob cannot do anything with a panel that has none of these */
export const mainControl = (p?: Panel) => p?.controls.find((c) => !isReadOnly(c));
export const TYPE_HINTS: Record<ControlType, string> = {
  slider: "調整一個數值，例如亮度或目標溫度",
  switch: "開或關",
  button: "執行一個動作，例如 script 或情境",
  plus_minus: "往左、往右各執行一個動作，適合紅外線遙控器",
  select: "從 HA 提供的選項選一個，例如冷氣的模式",
  text_select: "從你預先輸入的文字選一個，送到 text",
  color: "調整燈光的色相",
  date: "調整日期",
  time: "調整時間，例如鬧鐘",
  datetime: "調整日期和時間",
  sensor: "顯示數值或文字，例如濕度",
  binary_sensor: "顯示兩種狀態，例如窗戶是開還是關",
  event: "顯示最近發生的事件，例如按了哪個按鍵",
  device_tracker: "顯示在哪裡、是否在家",
  weather: "顯示天氣和預報",
};
export const DEFAULT_ICONS: Record<ControlType, string> = {
  slider: "brightness-6", switch: "power", button: "gesture-tap-button", plus_minus: "plus", select: "format-list-bulleted",
  text_select: "text-box-outline", color: "palette", date: "calendar", time: "clock-outline", datetime: "calendar-clock",
  sensor: "gauge", binary_sensor: "check-circle", event: "gesture-tap-button", device_tracker: "home-account", weather: "weather-partly-cloudy",
};
type PropertyRow = [name: string, domains: string[], min: number, max: number, step: number, unit: string];
export const PROPERTIES: Record<Property, PropertyRow> = {
  brightness: ["燈光的亮度", ["light"], 0, 100, 5, "%"],
  saturation: ["燈光的飽和度", ["light"], 0, 100, 5, "%"],
  color_temp: ["燈光的色溫", ["light"], 2200, 6500, 100, "K"],
  temperature: ["空調的目標溫度", ["climate"], 16, 30, 1, "°C"],
  percentage: ["風扇的風速", ["fan"], 0, 100, 10, "%"],
  position: ["窗簾的位置", ["cover"], 0, 100, 5, "%"],
  value: ["number 的數值", ["number", "input_number"], 0, 100, 1, ""],
};
export const SOURCES: Record<Source, [name: string, domains: string[]]> = {
  option: ["select 的選項", ["select", "input_select"]],
  hvac_mode: ["空調的模式", ["climate"]],
  fan_mode: ["空調的風速", ["climate"]],
  swing_mode: ["空調的擺動", ["climate"]],
  preset_mode: ["空調、風扇的預設模式", ["climate", "fan"]],
  mode: ["除濕機、加濕器的模式", ["humidifier"]],
  effect: ["燈光的特效", ["light"]],
  source: ["播放器的來源", ["media_player"]],
};
/** What the entity ID can start with. Slider and Select have a list for each property. */
const DOMAINS: Partial<Record<ControlType, string[]>> = {
  switch: ["switch", "light", "fan", "input_boolean", "humidifier"],
  text_select: ["text", "input_text"], color: ["light"], date: ["date", "input_datetime"], time: ["time", "input_datetime"],
  datetime: ["datetime", "input_datetime"], sensor: ["sensor", "number", "input_number", "input_text", "text", "counter"],
  binary_sensor: ["binary_sensor"], event: ["event"], device_tracker: ["device_tracker", "person"], weather: ["weather"],
};
export const domainsOf = (c: Control): string[] =>
  (c.type === "slider" ? PROPERTIES[c.property]?.[1] : c.type === "select" ? SOURCES[c.source ?? "option"]?.[1] : DOMAINS[c.type]) ?? [];
export const RUNNABLE = ["button", "input_button", "script", "scene", "automation"]; // these need no action name
export const BACK = { angle: 180, width: 60 };

export const EMPTY = (): Config => ({ version: 1, system: { ux: "normal", brightness: 80, screen_timeout: 60, vibration: true }, theme: { hue: 210 }, pages: [] });

export const controlsOf = (p: Page) => [...p.panels.flatMap((x) => x.controls), ...(p.info_own ? [p.info_own] : [])];
/** Between two angles, 0 to 180 */
export const distance = (a: number, b: number) => Math.abs(((a - b + 540) % 360 + 360) % 360 - 180);
export const collide = (a: Place, b: Place) => distance(a.angle, b.angle) < (a.width + b.width) / 2 - 0.5;

export const newId = (prefix: string) => prefix + Math.random().toString(36).slice(2, 9);

/** A copy with its own ids */
export const copyControl = (c: Control): Control => ({ ...structuredClone(c), id: newId("c") });
export function copyPanel(p: Panel): Panel {
  const groups = (p.groups ?? []).map((g) => ({ ...g, old: g.id, id: newId("g") }));
  return { id: newId("n"), name: p.name, groups: groups.map(({ id, kind, entity }) => ({ id, kind, entity })),
    controls: p.controls.map((c) => ({ ...copyControl(c), ...(c.group && { group: groups.find((g) => g.old === c.group)?.id }) })) };
}
export const groupOf = (p: Panel | undefined, c: Control | undefined) => p?.groups?.find((g) => g.id === c?.group);
/** Groups and single controls in their order */
export function unitsOf(p: Panel) {
  const units: { id: string; group?: Group; controls: Control[] }[] = [];
  for (const c of p.controls) {
    const group = groupOf(p, c), last = units.at(-1);
    if (group && last?.group === group) last.controls.push(c);
    else units.push({ id: group?.id ?? c.id, group, controls: [c] });
  }
  return units;
}
/** After controls were removed */
export function dropEmptyGroups(p: Panel) { p.groups = p.groups?.filter((g) => p.controls.some((c) => c.group === g.id)); }

const newAction = (): Action => ({ name: "", entity: "", data: {} });
export function newControl(type: ControlType, p: Panel): Control {
  const base = { id: newId("c"), name: "", icon: "", hue: null, layout: freePlace(type, p) };
  if (type === "slider") {
    const [, , min, max, step, unit] = PROPERTIES.brightness;
    return { ...base, type, name: "亮度", icon: "brightness-6", entity: "", property: "brightness", min, max, step, unit, immediate: true };
  }
  if (type === "switch") return { ...base, type, icon: "lightbulb", entity: "" };
  if (type === "button") return { ...base, type, name: "新按鈕", icon: "gesture-tap-button", action: newAction() };
  if (type === "plus_minus") return { ...base, type, name: "增減", icon: "brightness-6", up: newAction(), down: newAction() };
  if (type === "select") return { ...base, type, entity: "", source: "option", immediate: true };
  if (type === "text_select") return { ...base, type, entity: "", options: [], immediate: true };
  if (type === "color") return { ...base, type, entity: "", immediate: true };
  if (type === "sensor") return { ...base, type, entity: "", attribute: "", unit: "", decimals: null };
  return { ...base, type, entity: "" };
}
function freePlace(type: ControlType, p: Panel): Layout {
  const taken = p.controls.map((c) => c.layout);
  const center: Layout = { type: "center", angle: 0, width: 60 };
  if (type === "switch" && !taken.some((l) => l.type === "center")) return center;
  for (const width of [100, 60, 30]) {
    for (let step = 0; step < 72; step++) {
      const angle = step * 5;
      const place: Layout = { type: "border", angle, width };
      if (![...taken.filter((l) => l.type === "border"), BACK].some((l) => collide(l, place))) return place;
    }
  }
  return taken.some((l) => l.type === "center") ? { type: "border", angle: 0, width: 60 } : center;
}
export const newPanel = (p?: Page): Panel => ({ id: newId("n"), name: `Panel ${p ? p.panels.length + 1 : 1}`, controls: [] });
