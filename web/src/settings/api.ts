// What the device sends and takes, see components/knob_remote/web.h
import type { Config } from "./model";

export interface Status {
  connected: boolean;
  vibration: boolean;
  name: string;
  brightness?: number;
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
