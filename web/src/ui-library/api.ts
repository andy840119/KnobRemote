// What the device sends and takes, see Gallery::to_json() and Gallery::on_command() in components/knob_remote/gallery.cpp

export type Ring = "none" | "level" | "progress" | "spectrum" | "spin_direction" | "trigger" | "alert" | "waiting" | "page"
  | "progress_whole" | "rotation" | "meters" | "lights";
export type Middle = "none" | "value" | "icon" | "switch" | "plus_minus" | "status" | "reading";
export type Button = "none" | "text" | "icon";
/** An example panel. "none" is a full-screen UI. */
export type Panel = "none" | "few" | "many" | "colors" | "center";
/** How a panel is operated, see spec/device/interaction.md */
export type Ux = "normal" | "knob";
export type Lines = "none" | "thin" | "thick";
export type MiddleColor = "black" | "fixed" | "by_value";
export type Operation = "turn_left" | "turn_right" | "tap_middle" | "tap_button" | "enter" | "leave";

export interface Theme {
  overlay_lines: Lines;
  panel_lines: Lines;
  middle: MiddleColor;
}

/** What the parts show */
export interface Values {
  ring: Ring;
  middle: Middle;
  button: Button;
  panel: Panel;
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

export interface Library extends Values {
  active: boolean;
  brightness: number;  // percent, of the real screen
  theme: Theme;
  /** Only when the board collects complete pictures. Another `picture`: the screen has changed. */
  screen?: { width: number; height: number; swapped: boolean; picture: number };
  events: LibraryEvent[];
}

export type Command = Partial<Values> & { active?: boolean; brightness?: number; theme?: Partial<Theme>; do?: Operation };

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
