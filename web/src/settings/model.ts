// The settings of a device. Objects and rules: spec/model/.

/** 0 to 360, -1 for no colour, or null for the one of the page or of all pages */
export type Hue = number | null;
export type Property = "brightness" | "color_temp" | "temperature" | "percentage" | "position" | "value";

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
export type Control = Slider | Switch | Button | PlusMinus;
export type ControlType = Control["type"];

export interface Panel {
  id: string;
  name: string;
  controls: Control[];
}
export interface Page {
  id: string;
  name: string;
  hue: Hue;
  info_control: string | null;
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
};
export const TYPE_HINTS: Record<ControlType, string> = {
  slider: "調整一個數值，例如亮度或目標溫度",
  switch: "開或關",
  button: "執行一個動作，例如 script 或情境",
  plus_minus: "往左、往右各執行一個動作，適合紅外線遙控器",
};
type PropertyRow = [name: string, domains: string[], min: number, max: number, step: number, unit: string];
export const PROPERTIES: Record<Property, PropertyRow> = {
  brightness: ["燈光的亮度", ["light"], 0, 100, 5, "%"],
  color_temp: ["燈光的色溫", ["light"], 2200, 6500, 100, "K"],
  temperature: ["空調的目標溫度", ["climate"], 16, 30, 1, "°C"],
  percentage: ["風扇的風速", ["fan"], 0, 100, 10, "%"],
  position: ["窗簾的位置", ["cover"], 0, 100, 5, "%"],
  value: ["number 的數值", ["number", "input_number"], 0, 100, 1, ""],
};
export const SWITCH_DOMAINS = ["switch", "light", "fan", "input_boolean", "humidifier"];
export const RUNNABLE = ["button", "input_button", "script", "scene", "automation"]; // these need no action name
export const BACK = { angle: 180, width: 60 };

export const EMPTY = (): Config => ({ version: 1, system: { ux: "normal", brightness: 80, screen_timeout: 60, vibration: true }, theme: { hue: 210 }, pages: [] });

export const controlsOf = (p: Page) => p.panels.flatMap((x) => x.controls);
/** Between two angles, 0 to 180 */
export const distance = (a: number, b: number) => Math.abs(((a - b + 540) % 360 + 360) % 360 - 180);
export const collide = (a: Place, b: Place) => distance(a.angle, b.angle) < (a.width + b.width) / 2 - 0.5;

export const newId = (prefix: string) => prefix + Math.random().toString(36).slice(2, 9);

const newAction = (): Action => ({ name: "", entity: "", data: {} });
export function newControl(type: ControlType, p: Panel): Control {
  const base = { id: newId("c"), name: "", icon: "", hue: null, layout: freePlace(type, p) };
  if (type === "slider") {
    const [, , min, max, step, unit] = PROPERTIES.brightness;
    return { ...base, type, name: "亮度", icon: "brightness-6", entity: "", property: "brightness", min, max, step, unit, immediate: true };
  }
  if (type === "switch") return { ...base, type, icon: "lightbulb", entity: "" };
  if (type === "button") return { ...base, type, name: "新按鈕", icon: "gesture-tap-button", action: newAction() };
  return { ...base, type, name: "增減", icon: "brightness-6", up: newAction(), down: newAction() };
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
