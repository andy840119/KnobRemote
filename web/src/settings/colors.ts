// The same rules as knob_ui/theme.h
import type { Control, Page } from "./model";
import { store } from "./store";

type Rgb = number[];  // 0 to 1

function rgb(hue: number, s: number, l: number): Rgb {
  const a = s * Math.min(l, 1 - l);
  return [0, 8, 4].map((n) => { const k = (n + hue / 30) % 12; return l - a * Math.max(-1, Math.min(k - 3, 9 - k, 1)); });
}
const hex = (c: Rgb) => "#" + c.map((v) => Math.round(v * 255).toString(16).padStart(2, "0")).join("");
const luminance = (c: Rgb) => { const [r, g, b] = c.map((v) => (v <= 0.04045 ? v / 12.92 : ((v + 0.055) / 1.055) ** 2.4)); return 0.2126 * r + 0.7152 * g + 0.0722 * b; };
const contrast = (a: Rgb, b: Rgb) => { const [low, high] = [luminance(a), luminance(b)].sort((x, y) => x - y); return (high + 0.05) / (low + 0.05); };
const parse = (color: string): Rgb => [1, 3, 5].map((i) => parseInt(color.slice(i, i + 2), 16) / 255);
const BLACK = [0, 0, 0];

const DARK = { bg: "#000000", surface: "#24282d", text: "#ffffff", muted: "#b4bac2", level: "#5a626c" };
const LIGHT = { bg: "#f4f5f7", surface: "#d9dde3", text: "#101317", muted: "#48505a", level: "#a3acb7" };
/** The colours of the theme that are not chosen */
export const look = () => (store.config.theme.light ? LIGHT : DARK);

/** The first lightness from `from` on that is readable */
function readable(hue: number, s: number, from: number, step: number, other: Rgb, wanted: number) {
  for (let l = from; l > 0 && l < 1; l += step) if (contrast(rgb(hue, s, l), other) >= wanted) return hex(rgb(hue, s, l));
  return hex(rgb(hue, s, from));
}
/** `line`: icons and lines. `active`: areas that are on, with `ink` on them. `level`: the filled part of a slider */
export function palette(hue: number) {
  const { bg, surface, text, level } = look(), light = store.config.theme.light;
  if (hue < 0) return { line: text, active: text, ink: bg, inactive: surface, level };
  const active = readable(hue, 0.95, 0.55, 0.005, BLACK, 7);
  return {
    active, ink: "#000000", line: light ? readable(hue, 0.95, 0.55, -0.005, parse(bg), 3) : active,
    inactive: hex(rgb(hue, 0.55, light ? 0.84 : 0.15)),
    level: light ? readable(hue, 0.8, 0.6, 0.005, parse(text), 5) : readable(hue, 0.8, 0.4, -1 / 300, parse(text), 5),
  };
}
/** The background with a share of a colour in it. As style::tint(). */
export function tint(color: string, share: number) {
  const back = parse(look().bg);
  return hex(parse(color).map((v, i) => back[i] + (v - back[i]) * share));
}
/** The background of an item in the shade. As Palette::option(). */
export const optionColor = (hue: number, share: number) => tint(hue < 0 ? look().muted : palette(hue).active, share);
export const hueOf = (p: Page, c?: Control) => c?.hue ?? p.hue ?? store.config.theme.hue ?? -1;
