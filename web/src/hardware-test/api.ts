// What the device sends and takes, see Tests::to_json() in components/knob_remote/tests.cpp

export type Tab = "knob" | "touch" | "display" | "vibration" | "speaker" | "microphone" | "lights" | "battery";
export type Direction = "left" | "right" | "up" | "down";
export type MotorType = "linear" | "rotating";
export type Pattern = "indicator" | "bar_x" | "bar_y" | "checker" | "lines" | "gradient" | "red" | "green" | "blue" | "white" | "black";
export type Speed = "knob" | "slow" | "normal" | "fast";
export type LightMode = "off" | "red" | "green" | "blue" | "white" | "one_by_one";

/** Number, time in µs, kind, detail, value */
export type DeviceEvent = [id: number, us: number, kind: string, detail: string, value: number];

/** Only there when the board collects complete pictures */
interface Sending {
  in_step: boolean;
  from_bottom: boolean;
  refresh_us: number;
  fps: number;
  pictures: number;
  torn: number;
  longest_us: number;
  /** For one picture */
  average_us: { draw: number; send: number; wait: number; other: number };
}

export interface Display extends Partial<Sending> {
  pattern: Pattern;
  speed: Speed;
  place: number;
  whole: boolean;
  limit: number;
  brightness: number;
  show_fps: boolean;
}
export const hasSending = (display: Display): display is Display & Sending => display.pictures !== undefined;

export interface Microphone {
  state: "off" | "starting" | "running" | "failed";
  left: number;
  right: number;
}

export interface Battery {
  state: "unknown" | "battery" | "usb" | "implausible";
  mv?: number;
  percent?: number;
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
}

export async function readState(): Promise<State> {
  return (await fetch("api/test")).json();
}

export async function sendCommand(command: string) {
  const answer = await fetch("api/test", { method: "POST", headers: { "Content-Type": "text/plain" }, body: command });
  if (!answer.ok) throw new Error(String(answer.status));
}
