// What the device sends and takes, see components/knob_remote/web.h
import type { Config } from "./model";

export interface Status {
  connected: boolean;
  vibration: boolean;
  name: string;
  // These can also be changed on the device
  brightness?: number;
  night_brightness?: number;
  screen_timeout?: number;
  battery_timeout?: number;
  volume?: number;
  /** `vibration` says whether it has a motor */
  vibration_on?: boolean;
  /** It has a speaker */
  speaker?: boolean;
  /** Its level is known */
  has_battery?: boolean;
  /** The knob can end the deep sleep */
  can_deep_sleep?: boolean;
  battery_state?: "unknown" | "battery" | "usb" | "implausible";
  /** Only while it runs on the battery */
  battery_percent?: number;
  /** The level is calculated from the voltage. Only then it has the voltages below. */
  use_adc_battery_calculator?: boolean;
  /** Only while it runs on the battery */
  battery_mv?: number;
  /** 0 % and 100 % in the YAML of the board */
  battery_default_empty_mv?: number;
  battery_default_full_mv?: number;
  /** What the battery has had so far */
  battery_lowest_mv?: number;
  battery_highest_mv?: number;
  /** It takes new firmware from this page */
  update?: boolean;
  /** When the firmware was compiled, and with which version */
  built?: string;
  esphome?: string;
}
export interface DeviceError {
  where: string;  // id of the control, or empty
  code: string;
}

export const MAX_CONFIG_BYTES = 128 * 1024;

export async function readConfig(): Promise<Partial<Config>> {
  return (await fetch("api/config")).json();
}
export async function readStatus(): Promise<Status> {
  return (await fetch("api/status")).json();
}
/** Returns what is wrong with the settings. Without errors, the device uses them now. */
export async function sendConfig(body: string): Promise<DeviceError[]> {
  const answer = await fetch("api/config", { method: "POST", headers: { "Content-Type": "application/json" }, body });
  if (answer.status === 422) return (await answer.json()).errors;
  if (!answer.ok) throw new Error(String(answer.status));
  return [];
}
let last: Promise<unknown> = Promise.resolve();
/** Opens the pull-down shade on the device, at this item, or closes it. One after the other, so that the newest counts. */
export function showShade(id: string | null) {
  last = last.then(() => fetch("api/status", { method: "POST", body: `shade ${id ?? "close"}` })).catch(() => {});
}
/** The device plays it once. The settings stay as they are. Returns whether it has got it */
export async function playSound(id: string, volume: number) {
  try { return (await fetch("api/status", { method: "POST", body: `sound ${id} ${volume}` })).ok; } catch { return false; }
}
/** Forgets the highest and lowest voltage, for another battery */
export async function forgetBattery() {
  try { return (await fetch("api/status", { method: "POST", body: "battery reset" })).ok; } catch { return false; }
}
/** Returns whether the device has got it */
export async function restartDevice() {
  try { return (await fetch("api/status", { method: "POST", body: "restart" })).ok; } catch { return false; }
}
/** ESPHome's own update page. `progress` goes from 0 to 1. Returns whether the firmware was accepted. */
export function sendFirmware(file: File, progress: (part: number) => void): Promise<boolean> {
  const request = new XMLHttpRequest(), form = new FormData();
  form.append("file", file);
  request.upload.onprogress = (e) => { if (e.lengthComputable) progress(e.loaded / e.total); };
  request.open("POST", "update");
  return new Promise((done) => {
    request.onload = () => done(request.status === 200 && !/fail/i.test(request.responseText));
    request.onerror = () => done(false);
    request.send(form);
  });
}
