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

/** Where the time of one picture went, in µs. `other`: since the picture before it was sent. */
export type FrameTimes = [other: number, draw: number, wait: number, send: number];

export interface Library extends Values {
  active: boolean;
  brightness: number;  // percent, of the real screen
  /** Only when the board collects complete pictures. Another `picture`: the screen has changed. */
  screen?: { width: number; height: number; swapped: boolean; picture: number };
  measure: boolean;
  /** Only while `measure` is on. The newest pictures, the last one has the number `last`. refresh_us is 0 when it is not known. */
  frames?: { refresh_us: number; last: number; times: FrameTimes[] };
  events: LibraryEvent[];
}

export type Command = Partial<Values> & { active?: boolean; brightness?: number; measure?: boolean; do?: Operation };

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
/** RGB565, row by row */
export async function readScreen(): Promise<ArrayBuffer> {
  return (await check(await fetch("api/library/screen"))).arrayBuffer();
}
