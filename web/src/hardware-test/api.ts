// What the device sends and takes, see Tests::to_json() in components/knob_remote/tests.cpp.
// Only the tests. How fast the device draws is measured for every page, see ../debug/api.ts.

export type Tab = "knob" | "touch" | "display" | "vibration" | "speaker" | "microphone" | "lights" | "battery" | "sd_card";
export type Direction = "left" | "right" | "up" | "down";
export type MotorType = "linear" | "rotating";
export type Brake = "off" | "normal" | "strong" | "manual";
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
}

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

/** A vibration made on the page: for each step the strength in % and the time in ms. Below 0 it pushes the other way. */
export interface Custom {
  name: string;
  brake: Brake;
  steps: [strength: number, ms: number][];
}

/** Numbers up to 123 are effects of the chip, from 128 on they are the custom ones */
export interface Vibrations {
  short: number;
  long: number;
  customs: Custom[];
}

/** The sound of a vibration, from -100 to 100 */
export interface Recording {
  state: "idle" | "recording" | "done" | "failed";
  rate?: number;
  loudness?: number;
  samples?: number[];
}

export interface Motor extends Vibrations {
  ready: boolean;
  checking: boolean;
  result: "" | MotorType | "unknown" | "no_answer";
  type: MotorType;
  calibrated: boolean;
  /** Whether the brake "manual" works */
  can_push_back: boolean;
  /** Only with microphones, and while this test is shown */
  recording?: Recording;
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
