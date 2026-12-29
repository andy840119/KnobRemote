// The round screen of the device: a panel or an info card
import { svg } from "../common/dom";
import { arc, C, polar, text } from "../common/drawing";
import { controlError, overlapping } from "./checks";
import { hueOf, palette } from "./colors";
import { ICONS } from "./icons";
import type { Control, Page, Panel, Slider } from "./model";
import { controlsOf, TYPES } from "./model";
import { control, store } from "./store";

function glyph(name: string, x: number, y: number, size: number, fill: string) {
  return svg("path", { class: "glyph", d: ICONS[name], fill, transform: `translate(${x - size / 2} ${y - size / 2}) scale(${size / 24})` });
}
/** The preview shows switches as on and sliders at 60 %. */
const iconOf = (c: Control) => (c.type === "switch" && ICONS[c.icon + "-on"] ? c.icon + "-on" : c.icon) ||
  { button: "gesture-tap-button", switch: "power", slider: "brightness-6", plus_minus: "plus" }[c.type];
const LEVEL = 0.6;
function sample(c: Slider, short = false) {
  if (!(c.max > c.min) || !(c.step > 0)) return "—";
  const value = c.min + Math.round(((c.max - c.min) * LEVEL) / c.step) * c.step;
  const number = String(+value.toFixed(2));
  if (!short) return number;
  return number + (c.unit === "%" ? "%" : c.unit.startsWith("°") ? "°" : "");
}
/** What a panel shows below the icon. A switch shows its name, because its colour already tells the state. */
export const showState = (c: Control) => (c.show ?? (c.type === "slider" ? "state" : "name")) === "state";
export const titleOf = (c: Control) => c.name || ("entity" in c && c.entity) || TYPES[c.type];
/** Chinese characters are square, the others a bit more than half of that */
const textWidth = (s: string, size: number) => [...s].reduce((sum, char) => sum + (char > "\u2e80" ? 1 : 0.6) * size, 0);
function fit(s: string, size: number, width: number) {
  if (textWidth(s, size) <= width) return s;
  while (s && textWidth(s + "…", size) > width) s = [...s].slice(0, -1).join("");
  return s + "…";
}
const cut = (s: string, n: number) => ([...s].length > n ? [...s].slice(0, n - 1).join("") + "…" : s);

export function drawPanel(p: Page, pan: Panel) {
  const root = svg("svg", { viewBox: "-6 -6 372 372", class: "screen preview", role: "img", "aria-label": `${pan.name} 的預覽` },
    svg("circle", { cx: C, cy: C, r: 184, fill: "#000", stroke: "#6b737d", "stroke-width": 2 }));
  const problems = overlapping(pan);
  for (const c of pan.controls) {
    const colors = palette(hueOf(p, c)), on = c.type === "switch";
    const fill = on ? colors.active : colors.inactive, front = on ? "#000" : "#fff", tint = on ? "#000" : colors.active;
    const selected = c.id === store.view.control;
    const part = svg("g", { class: "part" + (selected ? " selected" : ""), "data-id": c.id });
    if (c.layout.type === "center") {
      part.append(svg("circle", { cx: C, cy: C, r: 106, fill }));
      if (selected) part.append(svg("circle", { cx: C, cy: C, r: 103.5, fill: "none", stroke: "#fff", "stroke-width": 5 }));
      const label = on && showState(c) ? "開啟" : fit(titleOf(c), 40, 180);
      if (c.type === "slider") {
        const y = C + 106 - 212 * LEVEL, x = Math.sqrt(106 ** 2 - (y - C) ** 2);
        part.append(svg("path", { d: `M${C - x} ${y}H${C + x}A106 106 0 ${+(LEVEL > 0.5)} 1 ${C - x} ${y}Z`, fill: colors.level }));
        if (selected) part.append(svg("circle", { cx: C, cy: C, r: 103.5, fill: "none", stroke: "#fff", "stroke-width": 5 }));
      }
      if (c.type === "slider" && showState(c)) {
        const value = sample(c), w = value.length * 36, unit = c.unit.length * 24;
        part.append(glyph(iconOf(c), C, 138, 64, front), text(C - unit / 2, 206, 64, front, value));
        if (c.unit) part.append(text(C + w / 2 + 4, c.unit.startsWith("°") ? 198 : 214, 40, front, c.unit));
      } else {
        part.append(glyph(iconOf(c), C, 150, 80, c.type === "slider" ? front : tint), text(C, 222, 40, front, label));
        if (c.type === "plus_minus") part.append(glyph("plus-minus-variant", C + 62, 120, 28, "#b4bac2"));
      }
    } else {
      const { angle, width } = c.layout, a = angle - width / 2 + 1, b = angle + width / 2 - 1;
      part.append(arc(a, b, 178, 64, fill));
      if (c.type === "slider") part.append(arc(a, a + (b - a) * LEVEL, 178, 64, colors.level));
      const [x, y] = polar(angle, 146), color = c.type === "slider" ? front : tint;
      const value = c.type === "slider" || on ? (showState(c) ? (on ? "開啟" : sample(c, true)) : titleOf(c)) : "";
      const w = textWidth(value, 24) + 4;
      const beside = Math.abs(Math.cos((angle * Math.PI) / 180)) > 0.7;
      const room = beside ? 228 * Math.sin((Math.min(width / 2, 90) * Math.PI) / 180) - 38 : 66;
      if (c.type === "plus_minus") part.append(glyph(iconOf(c), x, y - 12, 36, color), glyph("plus-minus-variant", x, y + 19, 22, "#b4bac2"));
      else if (!value || w > room) part.append(glyph(iconOf(c), x, y, 36, color));
      else if (beside) part.append(glyph(iconOf(c), x - (38 + w) / 2 + 16, y, 32, color), text(x + 19, y, 24, front, value));
      else part.append(glyph(iconOf(c), x, y - 17, 32, color), text(x, y + 17, 24, front, value));
      if (selected) part.append(arc(a, b, 178, 4, "#fff"), arc(a, b, 118, 4, "#fff"));
    }
    if (problems.has(c.id) || controlError(c)) {
      const [x, y] = c.layout.type === "center" ? [C, 92] : polar(c.layout.angle - c.layout.width / 2 + 9, 128);
      part.append(svg("circle", { cx: x, cy: y, r: 11, fill: "#ffb020" }), text(x, y, 18, "#000", "!"));
    }
    root.append(part);
  }
  root.append(arc(151, 209, 178, 64, "#24282d"), glyph("home-variant", C, C + 146, 36, "#fff"));
  const chosen = control();
  if (chosen?.layout.type === "border") {
    for (const end of [-1, 1]) {
      const [x, y] = polar(chosen.layout.angle + (end * chosen.layout.width) / 2, 146);
      root.append(svg("circle", { class: "grip", cx: x, cy: y, r: 11, "data-end": end }));
    }
  }
  return root;
}

export function drawInfoCard(p: Page) {
  const root = svg("svg", { viewBox: "-6 -6 372 372", class: "screen preview", role: "img", "aria-label": "Info card 的預覽" },
    svg("circle", { cx: C, cy: C, r: 184, fill: "#000", stroke: "#6b737d", "stroke-width": 2 }),
    svg("circle", { cx: C, cy: C, r: 180, fill: palette(hueOf(p)).inactive }));
  const c = infoControl(p);
  if (c) {
    // The same rules as container_info_card_ in ui.cpp
    const slider = c.type === "slider", name = titleOf(c), sub = (slider || c.type === "switch") && name !== p.name;
    const height = (slider ? 96 : 40) * 0.72, gap = slider ? 20 : 18;
    let y = C - (92 + gap + height + (sub ? 44 : 0)) / 2;
    root.append(glyph(iconOf(c), C, y + 28, 56, palette(hueOf(p, c)).active), text(C, y + 81, 24, "#b4bac2", cut(p.name, 10)));
    y += 92 + gap + height / 2;
    if (slider) {
      const value = sample(c), w = value.length * 54;
      root.append(text(C - (c.unit ? 20 : 0), y, 96, "#fff", value));
      if (c.unit) root.append(text(C - 20 + w / 2 + 12 + c.unit.length * 12, y + (c.unit.startsWith("°") ? -20 : 20), 40, "#b4bac2", c.unit));
    } else root.append(text(C, y, 40, "#fff", c.type === "switch" ? "開啟" : cut(name, 7)));
    if (sub) root.append(text(C, y + height / 2 + 34, 24, "#b4bac2", cut(name, 9)));
  } else root.append(text(C, C, 40, "#fff", cut(p.name, 7)));
  const count = store.config.pages.length, shown = Math.min(count, 10), at = store.config.pages.indexOf(p);
  const first = Math.max(0, Math.min(at - (shown - 3), count - shown));
  for (let i = 0; i < shown && count > 1; i++) {
    const here = first + i === at, middle = 180 - (i - (shown - 1) / 2) * 9, half = here ? 3 : 1.5;
    root.append(arc(middle - half, middle + half, 178, here ? 32 : 18, here ? "#fff" : "#b4bac2"));
  }
  return root;
}
const infoControl = (p: Page): Control | undefined => controlsOf(p).find((c) => c.id === p.info_control) || p.panels[0]?.controls[0];
