// The picture on the device

export interface PictureFormat { width: number; height: number; swapped: boolean }

/** Loads the picture into the canvas. The device sends RGB565, row by row. */
export async function loadScreen(canvas: HTMLCanvasElement, { width, height, swapped }: PictureFormat) {
  const answer = await fetch("api/screen");
  if (!answer.ok) throw new Error(String(answer.status));
  const data = new DataView(await answer.arrayBuffer());
  if (data.byteLength < width * height * 2) throw new Error("The picture is not complete");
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
}
