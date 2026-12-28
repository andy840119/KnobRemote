// What the device sends and takes, see Gallery::to_json() and Gallery::on_command() in components/knob_remote/gallery.cpp

export type Ring = "none" | "level" | "progress" | "spectrum" | "spin_direction" | "trigger" | "alert" | "waiting" | "page"
  | "progress_whole" | "rotation" | "meters" | "lights" | "hues" | "ticks";
export type Middle = "none" | "value" | "icon" | "switch" | "plus_minus" | "status" | "reading"
  | "color" | "options" | "options_many" | "date" | "time" | "datetime";
export type Button = "none" | "text" | "icon";
/** What is on the screen: a full-screen UI, one of four panels, a card over a panel, or Home */
export type View = "overlay" | "few" | "many" | "colors" | "center" | "card" | "card_text" | "weather" | "home" | "shade";
/** How a panel is operated, see spec/device/interaction.md */
export type Ux = "normal" | "knob";
export type Operation = "turn_left" | "turn_right" | "tap_middle" | "tap_button" | "swipe_left" | "swipe_right" | "swipe_up" | "swipe_down"
  | "enter" | "leave";

/** What the parts show */
export interface Values {
  ring: Ring;
  middle: Middle;
  button: Button;
  view: View;
  ux: Ux;
  check: boolean;
  hue: number;  // -1: no colour
  level: number;  // percent
  on: boolean;
  text: string;
  icon: string;
}

/** Number, time in ms, kind, detail, value */
export type LibraryEvent = [id: number, ms: number, kind: string, detail: string, value: number];

/** What the device shows about its own speed. The others need `fps`. */
export interface Monitor { fps: boolean; chart: boolean; cpu: boolean }
/** The newest movement on the screen. Averages of its pictures in µs. `idle`: nothing to draw, or too early for the next one. */
export interface Movement { pictures: number; longest: number; draw: number; send: number; wait: number; other: number; idle: number }

export interface Library extends Values {
  active: boolean;
  brightness: number;  // percent, of the real screen
  /** Only when the board collects complete pictures. Another `picture`: the screen has changed. */
  screen?: { width: number; height: number; swapped: boolean; picture: number };
  monitor: Monitor;
  recording: "none" | "running" | "done" | "failed";
  /** Only after the device measured, and after something has moved */
  movement?: Movement;
  /** Reports of the touchscreen in a second, for the last finger that moved */
  touch_rate?: number;
  events: LibraryEvent[];
}

export type Command = Partial<Values> & { active?: boolean; brightness?: number; monitor?: Partial<Monitor>; record?: number; do?: Operation };

async function check(answer: Response) {
  if (!answer.ok) throw new Error(String(answer.status));
  return answer;
}

export async function readLibrary(): Promise<Library> {
  return (await check(await fetch("api/library"))).json();
}
export async function sendLibrary(command: Command) {
  await check(await fetch("api/library", { method: "POST", headers: { "Content-Type": "application/json" }, body: JSON.stringify(command) }));
}
/** JSON, see Recorder in components/knob_remote/recorder.h */
export async function readRecording(): Promise<string> {
  return (await check(await fetch("api/library/recording"))).text();
}
/** RGB565, row by row */
export async function readScreen(): Promise<ArrayBuffer> {
  return (await check(await fetch("api/library/screen"))).arrayBuffer();
}
