// The settings of a device. Objects and rules: spec/model/.
import type { Language } from "../common/i18n";
import type { TimeZone } from "./time-zone";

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
  /** Another address of the web page: <name>.local */
  name?: string;
  language: Language;
  /** Not set: the one of Home Assistant */
  time_zone?: TimeZone | null;
}
export interface Theme {
  light?: boolean;
}
export type ShadeType = "settings" | "brightness" | "screen_off" | "vibration" | "sound" | "address";
/** In the pull-down shade of the device */
export interface ShadeItem {
  id: string;
  type: ShadeType;
}
export interface Config {
  version: number;
  system: System;
  theme: Theme;
  /** What Home will show. Not used yet, but they are kept. */
  pages: unknown[];
  shade: ShadeItem[];
}

export const EMPTY = (): Config => ({ version: 1, pages: [],
  system: { ux: "normal", brightness: 80, night: false, night_from: "22:00", night_to: "07:00", night_brightness: 20, screen_timeout: 60, battery_timeout: -1,
    vibration: true, volume: 70, name: "", language: "zh-TW", time_zone: null },
  theme: { light: false },
  shade: [{ id: "s1", type: "brightness" }, { id: "s2", type: "settings" }] });

export const newId = (prefix: string) => prefix + Math.random().toString(36).slice(2, 9);
