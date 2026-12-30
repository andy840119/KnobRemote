// The settings of a device. Objects and rules: spec/model/.
import type { Language } from "../common/i18n";
import type { TimeZone } from "./time-zone";

/** 0 to 360, -1 for no colour, or null for the usual one */
export type Hue = number | null;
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
  light?: boolean;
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
  /** What Home will show. Not used yet, but they are kept. */
  pages: unknown[];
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

export const newTimer = (id: string, seconds: number | null = null): Timer => ({ id, type: "timer", name: "", icon: "", hue: null, seconds });

export const EMPTY = (): Config => ({ version: 1, pages: [],
  system: { ux: "normal", brightness: 80, night: false, night_from: "22:00", night_to: "07:00", night_brightness: 20, screen_timeout: 60, battery_timeout: -1,
    vibration: true, volume: 70, timer_sound: "chime", name: "", language: "zh-TW", time_zone: null },
  theme: { light: false },
  shade: [{ id: "s1", type: "brightness" }, newTimer("s2"), { id: "s3", type: "settings" }],
  timer: { steps: usualSteps() } });

export const newId = (prefix: string) => prefix + Math.random().toString(36).slice(2, 9);
