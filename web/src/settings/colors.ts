// The same rules as style.h
import type { Control, Page } from "./model";
import { store } from "./store";

type Rgb = number[];  // 0 to 1

function rgb(hue: number, s: number, l: number): Rgb {
  const a = s * Math.min(l, 1 - l);
  return [0, 8, 4].map((n) => { const k = (n + hue / 30) % 12; return l - a * Math.max(-1, Math.min(k - 3, 9 - k, 1)); });
}
const hex = (c: Rgb) => "#" + c.map((v) => Math.round(v * 255).toString(16).padStart(2, "0")).join("");
export function palette(hue: number) {
  if (hue < 0) return { active: "#ffffff", inactive: "#24282d", level: "#5a626c" };
  const luminance = (c: Rgb) => { const [r, g, b] = c.map((v) => (v <= 0.04045 ? v / 12.92 : ((v + 0.055) / 1.055) ** 2.4)); return 0.2126 * r + 0.7152 * g + 0.0722 * b; };
  let active: Rgb = [], level: Rgb = [];
  for (let l = 0.55; l < 1; l += 0.005) {
    active = rgb(hue, 0.95, l);
    if ((luminance(active) + 0.05) / 0.05 >= 7) break;
  }
  for (let l = 0.4; l > 0; l -= 1 / 300) {
    level = rgb(hue, 0.8, l);
    if (1.05 / (luminance(level) + 0.05) >= 5) break;
  }
  return { active: hex(active), inactive: hex(rgb(hue, 0.55, 0.15)), level: hex(level) };
}
export const hueOf = (p: Page, c?: Control) => c?.hue ?? p.hue ?? store.config.theme.hue ?? -1;
