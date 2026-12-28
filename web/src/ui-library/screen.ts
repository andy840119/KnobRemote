// A copy of the picture on the device
import { type Library, readScreen } from "./api";

const REST_MS = 400;  // between two pictures, because sending them takes time from the device

let shown = -1, busy = false;

async function load(canvas: HTMLCanvasElement, { width, height, swapped, picture }: NonNullable<Library["screen"]>) {
  const data = new DataView(await readScreen());
  if (data.byteLength < width * height * 2) return;
  const image = new ImageData(width, height);
  for (let i = 0; i < width * height; i++) {
    const pixel = data.getUint16(i * 2, !swapped), at = i * 4;
    image.data[at] = ((pixel >> 11) * 255) / 31;
    image.data[at + 1] = (((pixel >> 5) & 63) * 255) / 63;
    image.data[at + 2] = ((pixel & 31) * 255) / 31;
    image.data[at + 3] = 255;
  }
  canvas.width = width;
  canvas.height = height;
  canvas.getContext("2d")?.putImageData(image, 0, 0);
  shown = picture;
}

/** Loads the picture when it has changed. Call it for every answer of the device. */
export async function updateScreen(canvas: HTMLCanvasElement, screen: Library["screen"]) {
  if (busy || !screen || screen.picture === shown) return;
  busy = true;
  try {
    await load(canvas, screen);
  } catch {
    // The next answer tries again
  }
  setTimeout(() => { busy = false; }, REST_MS);
}
export const forgetScreen = () => { shown = -1; };
