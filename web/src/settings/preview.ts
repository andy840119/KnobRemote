// For pictures of the round screen of the device
import { svg } from "../common/dom";
import { SHADE_ICONS } from "virtual:icons";

export function glyph(name: string, x: number, y: number, size: number, fill: string) {
  return svg("path", { class: "glyph", d: SHADE_ICONS[name], fill, transform: `translate(${x - size / 2} ${y - size / 2}) scale(${size / 24})` });
}
/** Chinese characters are square, the others a bit more than half of that */
const textWidth = (s: string, size: number) => [...s].reduce((sum, char) => sum + (char > "\u2e80" ? 1 : 0.6) * size, 0);
export function fit(s: string, size: number, width: number) {
  if (textWidth(s, size) <= width) return s;
  while (s && textWidth(s + "…", size) > width) s = [...s].slice(0, -1).join("");
  return s + "…";
}
