// A copy of the picture on the device
import { loadScreen } from "../common/screen";
import type { Library } from "./api";

const REST_MS = 400;  // between two pictures, because sending them takes time from the device

let shown = -1, busy = false;

/** Loads the picture when it has changed. Call it for every answer of the device. */
export async function updateScreen(canvas: HTMLCanvasElement, screen: Library["screen"]) {
  if (busy || !screen || screen.picture === shown) return;
  busy = true;
  try {
    await loadScreen(canvas, screen);
    shown = screen.picture;
  } catch {
    // The next answer tries again
  }
  setTimeout(() => { busy = false; }, REST_MS);
}
export const forgetScreen = () => { shown = -1; };
