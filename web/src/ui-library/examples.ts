// The examples to choose from, and the names of the parts. The names are the ones in design/device/ui-library/.
import { t } from "../common/i18n";
import type { Button, Command, LibraryEvent, Middle, Ring, Ux, Values, View } from "./api";

export const RINGS: Record<Ring, string> = {
  none: t("ui_library.options.none"), level: "ring-level", progress: "ring-progress", spectrum: "ring-spectrum", spin_direction: "ring-spin-direction",
  trigger: "ring-trigger", alert: "ring-alert", waiting: "ring-waiting", page: "ring-page",
  progress_whole: t("ui_library.options.ring_progress"), rotation: "ring-rotation", meters: "ring-meters", lights: "ring-lights", hues: t("ui_library.options.ring_spectrum"),
  ticks: "ring-ticks",
};
export const MIDDLES: Record<Middle, string> = {
  none: t("ui_library.options.none"), value: "middle-value", icon: "middle-icon", switch: t("ui_library.options.middle_icon_switch"), plus_minus: t("ui_library.options.middle_icon_plus_minus"), status: "middle-status",
  reading: "middle-reading", color: "middle-color", options: t("ui_library.options.middle_options_few"), options_many: t("ui_library.options.middle_options_many"),
  date: t("ui_library.options.middle_fields_date"), time: t("ui_library.options.middle_fields_time"), datetime: t("ui_library.options.middle_fields_date_time"),
};
export const BUTTONS: Record<Button, string> = { none: t("ui_library.options.none"), text: "ring-bottom-button", icon: t("ui_library.options.ring_bottom_play") };

export const UX: Record<Ux, string> = { normal: t("ui_library.ux.normal"), knob: "Knob UX" };
export const UX_HOW: Record<Ux, string> = {
  normal: t("ui_library.ux.normal_description"),
  knob: t("ui_library.ux.knob_description"),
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
const panel = (name: string, key: View) => view(name, t("ui_library.ux.change_panel"), key);

export type Kind = "overlay" | "panel" | "home";
export const KINDS: Record<Kind, string> = { overlay: t("ui_library.kinds.overlay"), panel: "Panel", home: t("ui_library.kinds.home") };
export const kindOf = ({ view }: Values): Kind =>
  view === "overlay" ? "overlay" : view === "home" || view === "shade" ? "home" : "panel";
/** Only the controls of a panel are operated in two ways */
export const isPanel = ({ view }: Values) => ["few", "many", "colors", "center"].includes(view);

export const EXAMPLES: Record<Kind, Record<string, Example>> = {
  overlay: {
    slider: overlay(t("control.type_names.slider"), t("ui_library.examples.slider_description"),
      { ring: "level", middle: "value", button: "text", hue: 45, level: 60, text: t("common.brightness"), icon: "lightbulb" }),
    apply: overlay(t("ui_library.examples.slider_check"), t("ui_library.examples.slider_check_description"),
      { ring: "level", middle: "value", button: "text", check: true, hue: 200, level: 50, text: t("common.volume"), icon: "speaker" }),
    temperature: overlay(t("ui_library.examples.color_temperature"), t("ui_library.examples.color_temperature_description"),
      { ring: "spectrum", middle: "value", button: "text", hue: 45, level: 40, text: t("ui_library.examples.color_temperature"), icon: "thermometer" }),
    plus_minus: overlay(t("control.type_names.plus_minus"), t("ui_library.examples.plus_minus_description"),
      { ring: "spin_direction", middle: "plus_minus", button: "text", hue: 45, text: t("common.brightness"), icon: "brightness-6" }),
    button: overlay(t("control.type_names.button"), t("ui_library.examples.button_description"),
      { ring: "trigger", middle: "icon", button: "none", hue: 280, text: t("ui_library.examples.movie_mode"), icon: "movie-open" }),
    switch: overlay(t("control.type_names.switch"), t("ui_library.examples.switch_description"),
      { ring: "trigger", middle: "switch", button: "none", hue: 45, text: t("ui_library.examples.bedroom_light"), icon: "lightbulb" }),
    options: overlay(t("ui_library.examples.select_few"), t("ui_library.examples.select_few_description"),
      { ring: "page", middle: "options", button: "text", hue: 200 }),
    options_many: overlay(t("ui_library.examples.select_many"), t("ui_library.examples.select_many_description"),
      { ring: "page", middle: "options_many", button: "text", hue: 200 }),
    color: overlay(t("control.type_names.color"), t("ui_library.examples.color_description"),
      { ring: "hues", middle: "color", button: "text", check: true, level: 60, text: t("ui_library.examples.light_color"), icon: "palette" }),
    date: overlay(t("control.type_names.date"), t("ui_library.examples.date_description"),
      { ring: "ticks", middle: "date", button: "text", check: true, hue: 145, text: t("ui_library.examples.date") }),
    time: overlay(t("control.type_names.time"), t("ui_library.examples.time_description"),
      { ring: "ticks", middle: "time", button: "text", check: true, hue: 145, text: t("common.time") }),
    datetime: overlay(t("control.type_names.datetime"), t("ui_library.examples.date_time_description"),
      { ring: "ticks", middle: "datetime", button: "text", check: true, hue: 145, text: t("ui_library.examples.date_time") }),
    countdown: overlay(t("common.countdown"), t("ui_library.examples.countdown_description"),
      { ring: "progress", middle: "value", button: "icon", hue: 200, level: 100, text: t("common.countdown"), icon: "timer-outline" }),
    time_is_up: overlay(t("ui_library.examples.time_up"), t("ui_library.examples.time_up_description"),
      { ring: "alert", middle: "status", button: "none", hue: 0, text: t("ui_library.examples.time_up"), icon: "bell-ring" }),
    connecting: overlay(t("ui_library.examples.connecting"), t("ui_library.examples.connecting_description"),
      { ring: "waiting", middle: "status", button: "none", hue: 210, text: t("ui_library.examples.connecting"), icon: "wifi-sync" }),
    rotation: overlay(t("ui_library.examples.knob_position"), t("ui_library.examples.knob_position_description"),
      { ring: "rotation", middle: "reading", button: "none", hue: 210, text: t("common.knob") }),
    battery: overlay(t("ui_library.examples.battery_level"), t("ui_library.examples.battery_level_description"),
      { ring: "progress_whole", middle: "reading", button: "none", hue: 210, level: 60, text: t("common.battery") }),
    meters: overlay(t("ui_library.examples.stereo_volume"), t("ui_library.examples.stereo_volume_description"),
      { ring: "meters", middle: "reading", button: "none", hue: 210, level: 60, text: t("common.microphone") }),
    lights: overlay(t("common.light_ring"), t("ui_library.examples.light_ring_description"),
      { ring: "lights", middle: "reading", button: "none", hue: 210, text: t("common.light_ring") }),
  },
  panel: {
    few: panel(t("ui_library.examples.panel_few"), "few"),
    many: panel(t("ui_library.examples.panel_many"), "many"),
    colors: panel(t("ui_library.examples.panel_colors"), "colors"),
    center: panel(t("ui_library.examples.panel_value"), "center"),
    card: view(t("ui_library.examples.card_value"), t("ui_library.examples.card_description"), "card",
      { hue: 200, level: 45, text: t("ui_library.examples.humidity"), icon: "water-percent" }),
    card_text: view(t("ui_library.examples.card_text"), t("ui_library.examples.card_description"), "card_text",
      { hue: 200, text: t("ui_library.examples.washing_machine"), icon: "power-plug" }),
    weather: view(t("ui_library.examples.weather"), t("ui_library.examples.weather_description"), "weather"),
  },
  home: {
    home: view("Home", t("ui_library.examples.home_description"), "home", { hue: 45 }),
    shade: view(t("shade.title"), t("ui_library.examples.shade_description"), "shade",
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

const DETAILS: Record<string, string> = { left: t("ui_library.events.to_left"), right: t("ui_library.events.to_right"), up: t("ui_library.events.to_top"), down: t("ui_library.events.to_bottom"), middle: t("ui_library.middle"), button: t("ui_library.button"), outside: t("ui_library.events.outside"), on: t("common.on"), off: t("common.off") };
export function describe([, , kind, detail, value]: LibraryEvent): string {
  const where = DETAILS[detail] ?? detail;
  switch (kind) {
    case "turn": return t("ui_library.events.turn", { direction: where, count: value });
    case "tap":
      if (detail === "item") return t("ui_library.events.select", { number: value + 1 });
      if (detail === "field") return t("ui_library.events.tap", { target: [t("ui_library.events.year"), t("ui_library.events.month"), t("ui_library.events.day"), t("shade.timer.hours"), t("shade.timer.minutes")][value] });
      return t("ui_library.events.tap", { target: where });
    case "limit": return t("ui_library.events.at_end", { direction: where });
    case "apply": return value < 0 ? t("ui_library.events.apply") : t("ui_library.events.apply_value", { value });
    case "switch": return t("ui_library.events.toggle", { value: where });
    case "run": return t("ui_library.events.run");
    case "time_is_up": return t("ui_library.examples.time_up");
    case "hold": return t("ui_library.events.hold");
    case "hold_release": return t("ui_library.events.release");
    case "swipe": return t("ui_library.events.swipe", { direction: where });
    case "press_swipe": return t("ui_library.events.drag_slowly", { direction: where });
    case "drag": return t("ui_library.events.drag", { direction: where, result: value ? "" : t("ui_library.events.moved_back") });
    default: return kind;
  }
}
