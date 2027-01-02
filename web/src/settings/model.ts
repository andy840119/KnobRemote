// The settings of a device. Objects and rules: spec/model/.
import type { Language } from "../common/i18n";
import { t } from "../common/i18n";
import type { TimeZone } from "./time-zone";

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
export interface System {
  ux: string;
  brightness: number;
  /** At night, the screen has another brightness */
  night?: boolean;
  night_from?: string;
  night_to?: string;
  night_brightness?: number;
  /** Seconds, 0 for never */
  screen_timeout: number;
  /** Instead of screen_timeout while running on the battery. -1: the same */
  battery_timeout?: number;
  /** Seconds without any use until the deep sleep, only on the battery. 0: never */
  deep_sleep?: number;
  /** mV at 0 % and at 100 %. Both, or none: then those in the YAML of the board */
  battery_empty?: number;
  battery_full?: number;
  vibration: boolean;
  /** %, 0 for no sound */
  volume: number;
  /** One of SOUNDS, when the time of a timer is up */
  timer_sound: string;
  /** Another address of the web page: <name>.local */
  name?: string;
  language: Language;
  /** Not set: the one of Home Assistant */
  time_zone?: TimeZone | null;
}
export interface Theme {
  /** Of all pages */
  hue: Hue;
  light?: boolean;
  /** What belongs to Home and not to a page */
  home_hue?: Hue;
}
export type ShadeType = "settings" | "brightness" | "screen_off" | "vibration" | "sound" | "address" | "timer";
/** In the pull-down shade of the device */
export type ShadeItem = { id: string; type: Exclude<ShadeType, "timer"> } | Timer;
export interface Timer {
  id: string;
  type: "timer";
  name: string;
  /** Empty for the usual one */
  icon: string;
  hue: Hue;
  /** null: the user chooses the time on the device */
  seconds: number | null;
}
/** From the end of the one before it until this time, one step of the knob adds this much. Seconds */
export interface TimerStep {
  until: number;
  step: number;
}
export interface Config {
  version: number;
  system: System;
  theme: Theme;
  pages: Page[];
  shade: ShadeItem[];
  /** Of all timers */
  timer: { steps: TimerStep[] };
}
export const MAX_SHADE_ITEMS = 10;
export const MAX_STEPS = 12;
export const MAX_TIMER_SECONDS = 24 * 3600;
/** The same as in time_steps.h */
export const usualSteps = (): TimerStep[] => [[180, 15], [300, 30], [600, 60], [1200, 300], [1800, 600], [3600, 900], [7200, 1800], [14400, 3600], [43200, 7200]]
  .map(([until, step]) => ({ until: until!, step: step! }));

export const TYPES: Record<ControlType, string> = {
  slider: t("control.type_names.slider"),
  switch: t("control.type_names.switch"),
  button: t("control.type_names.button"),
  plus_minus: t("control.type_names.plus_minus"),
  select: t("control.type_names.select"),
  text_select: t("control.type_names.text_select"),
  color: t("control.type_names.color"),
  date: t("control.type_names.date"),
  time: t("control.type_names.time"),
  datetime: t("control.type_names.datetime"),
  sensor: t("control.type_names.sensor"),
  binary_sensor: t("control.type_names.binary_sensor"),
  event: t("control.type_names.event"),
  device_tracker: t("control.type_names.device_tracker"),
  weather: t("control.type_names.weather"),
};
export const READ_ONLY: ControlType[] = ["sensor", "binary_sensor", "event", "device_tracker", "weather"];
export const isReadOnly = (c: Control): c is Reading => READ_ONLY.includes(c.type);
/** The knob cannot do anything with a panel that has none of these */
export const mainControl = (p?: Panel) => p?.controls.find((c) => !isReadOnly(c));
export const TYPE_HINTS: Record<ControlType, string> = {
  slider: t("control.types.slider"),
  switch: t("control.types.switch"),
  button: t("control.types.button"),
  plus_minus: t("control.types.plus_minus"),
  select: t("control.types.select"),
  text_select: t("control.types.text_select"),
  color: t("control.types.color"),
  date: t("control.types.date"),
  time: t("control.types.time"),
  datetime: t("control.types.datetime"),
  sensor: t("control.types.sensor"),
  binary_sensor: t("control.types.binary_sensor"),
  event: t("control.types.event"),
  device_tracker: t("control.types.device_tracker"),
  weather: t("control.types.weather"),
};
export const DEFAULT_ICONS: Record<ControlType, string> = {
  slider: "brightness-6", switch: "power", button: "gesture-tap-button", plus_minus: "plus", select: "format-list-bulleted",
  text_select: "text-box-outline", color: "palette", date: "calendar", time: "clock-outline", datetime: "calendar-clock",
  sensor: "gauge", binary_sensor: "check-circle", event: "gesture-tap-button", device_tracker: "home-account", weather: "weather-partly-cloudy",
};
type PropertyRow = [name: string, domains: string[], min: number, max: number, step: number, unit: string];
export const PROPERTIES: Record<Property, PropertyRow> = {
  brightness: [t("control.properties.brightness"), ["light"], 0, 100, 5, "%"],
  saturation: [t("control.properties.saturation"), ["light"], 0, 100, 5, "%"],
  color_temp: [t("control.properties.color_temperature"), ["light"], 2200, 6500, 100, "K"],
  temperature: [t("control.properties.temperature"), ["climate"], 16, 30, 1, "°C"],
  percentage: [t("control.properties.fan_speed"), ["fan"], 0, 100, 10, "%"],
  position: [t("control.properties.cover_position"), ["cover"], 0, 100, 5, "%"],
  value: [t("control.properties.number"), ["number", "input_number"], 0, 100, 1, ""],
};
export const SOURCES: Record<Source, [name: string, domains: string[]]> = {
  option: [t("control.sources.select"), ["select", "input_select"]],
  hvac_mode: [t("control.sources.climate_mode"), ["climate"]],
  fan_mode: [t("control.sources.climate_fan"), ["climate"]],
  swing_mode: [t("control.sources.climate_swing"), ["climate"]],
  preset_mode: [t("control.sources.preset"), ["climate", "fan"]],
  mode: [t("control.sources.humidifier_mode"), ["humidifier"]],
  effect: [t("control.sources.light_effect"), ["light"]],
  source: [t("control.sources.media_source"), ["media_player"]],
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

export const newTimer = (id: string, seconds: number | null = null): Timer => ({ id, type: "timer", name: "", icon: "", hue: null, seconds });

export const EMPTY = (): Config => ({ version: 1, pages: [],
  system: { ux: "normal", brightness: 80, night: false, night_from: "22:00", night_to: "07:00", night_brightness: 20, screen_timeout: 60, battery_timeout: -1, deep_sleep: 0,
    vibration: true, volume: 70, timer_sound: "chime", name: "", language: "zh-TW", time_zone: null },
  theme: { hue: 210, light: false, home_hue: -1 },
  shade: [{ id: "s1", type: "brightness" }, newTimer("s2"), { id: "s3", type: "settings" }],
  timer: { steps: usualSteps() } });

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
    return { ...base, type, name: t("common.brightness"), icon: "brightness-6", entity: "", property: "brightness", min, max, step, unit, immediate: true };
  }
  if (type === "switch") return { ...base, type, icon: "lightbulb", entity: "" };
  if (type === "button") return { ...base, type, name: t("control.new_button"), icon: "gesture-tap-button", action: newAction() };
  if (type === "plus_minus") return { ...base, type, name: t("control.new_plus_minus"), icon: "brightness-6", up: newAction(), down: newAction() };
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
