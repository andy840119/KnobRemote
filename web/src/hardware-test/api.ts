// What the device sends and takes, see Tests::to_json() in components/knob_remote/tests.cpp.
// Only the tests. How fast the device draws is measured for every page, see ../debug/api.ts.

export type Tab = "knob" | "touch" | "display" | "vibration" | "speaker" | "microphone" | "lights" | "battery" | "sd_card";
export type Direction = "left" | "right" | "up" | "down";
export type MotorType = "linear" | "rotating";
export type Pattern = "indicator" | "bar_x" | "bar_y" | "checker" | "lines" | "gradient" | "red" | "green" | "blue" | "white" | "black";
export type Speed = "knob" | "slow" | "normal" | "fast";
export type LightMode = "off" | "red" | "green" | "blue" | "white" | "one_by_one";

/** Number, time in µs, kind, detail, value */
export type DeviceEvent = [id: number, us: number, kind: string, detail: string, value: number];

export interface Display {
  pattern: Pattern;
  speed: Speed;
  place: number;
  whole: boolean;
  limit: number;
  brightness: number;
  show_fps: boolean;
  /** How pictures go to the screen, to find out why it flickers. Only there when the board collects complete pictures. */
  in_step?: boolean;
  from_bottom?: boolean;
}

export interface Microphone {
  state: "off" | "starting" | "running" | "failed";
  left: number;
  right: number;
}

export interface Battery {
  state: "unknown" | "battery" | "usb" | "implausible";
  mv?: number;
  percent?: number;
  calibration: Calibration;
  /** What the calibration has measured: the voltages at 100 %, 95 % and so on down to 0 %, and the time from full to empty */
  curve?: { seconds: number; mv: number[] };
}

/** The states after `discharging` are results */
export interface Calibration {
  state: "idle" | "charging" | "discharging" | "done" | "not_full" | "usb" | "restarted";
  /** Only while it runs: since USB was unplugged, or before that since the start */
  seconds?: number;
  /** It ends at this voltage, to protect the battery */
  end_mv: number;
}

export const isCalibrating = (state: State | null) => ["charging", "discharging"].includes(state?.battery?.calibration.state ?? "");

export type SdError = "no_card" | "card" | "format" | "write" | "read" | "content" | "remove";

export interface SdCard {
  state: "idle" | "testing" | "passed" | "failed";
  /** Only when it failed */
  error?: SdError;
  /** The size of the card */
  mb?: number;
}

export interface Lights {
  mode: LightMode;
  count: number;
  current: number;
}

export interface Motor {
  ready: boolean;
  checking: boolean;
  result: "" | MotorType | "unknown" | "no_answer";
  type: MotorType;
  calibrated: boolean;
  short: number;
  long: number;
  hz: number[];
}

export interface State {
  active: true;
  tab: Tab;
  tabs: Tab[];
  events: DeviceEvent[];
  lines: { pin: number }[];
  steps_per_turn: number;
  position: number;
  left: number;
  right: number;
  touch?: [number, number] | null;
  sound?: "idle" | "playing" | "failed";
  motor?: Motor;
  // Only while their test is shown
  display?: Display;
  microphone?: Microphone;
  battery?: Battery;
  lights?: Lights;
  sd_card?: SdCard;
}

/** Without a running test, the device only says so */
export async function readState(): Promise<State | { active: false }> {
  return (await fetch("api/test")).json();
}

export async function sendCommand(command: string) {
  const answer = await fetch("api/test", { method: "POST", headers: { "Content-Type": "text/plain" }, body: command });
  if (!answer.ok) throw new Error(String(answer.status));
}
