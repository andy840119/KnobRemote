// What the device sends and takes, see Debug in components/knob_remote/debug.h

/** What the device shows about its own speed. The others need `fps`. */
export interface Monitor { fps: boolean; chart: boolean; cpu: boolean }
/** The newest movement on the screen. Averages of its pictures in µs. `busy`: until the next one could start, less than the
 * sum when the device sends one while it draws the next. `idle`: nothing to draw, or too early for the next one. */
export interface Movement { pictures: number; longest: number; busy: number; draw: number; send: number; wait: number; other: number; idle: number }
export interface Screen { width: number; height: number; swapped: boolean }

export interface Debug {
  /** Only when the board collects complete pictures. Without it, nothing here works. */
  screen?: Screen;
  monitor: Monitor;
  /** The whole screen is drawn all the time, to see how fast it can be */
  redraw: boolean;
  /** Drawn in the last second */
  pictures: number;
  recording: "none" | "running" | "done" | "failed";
  /** Only after the device measured, and after something has moved */
  movement?: Movement;
  /** Reports of the touchscreen in a second, for the last finger that moved */
  touch_rate?: number;
}
export type Command = { monitor?: Partial<Monitor>; redraw?: boolean; record?: number };

async function check(answer: Response) {
  if (!answer.ok) throw new Error(String(answer.status));
  return answer;
}
export async function readDebug(): Promise<Debug> {
  return (await check(await fetch("api/debug"))).json();
}
export async function sendDebug(command: Command) {
  await check(await fetch("api/debug", { method: "POST", headers: { "Content-Type": "application/json" }, body: JSON.stringify(command) }));
}
/** JSON, see Recorder in components/knob_remote/recorder.h */
export async function readRecording(): Promise<Blob> {
  return (await check(await fetch("api/debug/recording"))).blob();
}
