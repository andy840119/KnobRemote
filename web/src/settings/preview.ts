// The round screen of the device: a panel or an info card
import { t } from "../common/i18n";
import { svg } from "../common/dom";
import { arc, C, polar, text } from "../common/drawing";
import { controlError, itemError, overlapping } from "./checks";
import { hueOf, look, palette, tint } from "./colors";
import { ICONS } from "virtual:icons";
import type { Control, InfoItem, Page, Panel, Property, Slider } from "./model";
import { controlsOf, DEFAULT_ICONS, isReadOnly, mainControl, newId, TYPES } from "./model";
import { control, store } from "./store";

export function glyph(name: string, x: number, y: number, size: number, fill: string, icons = ICONS) {
  return svg("path", { class: "glyph", d: icons[name], fill, transform: `translate(${x - size / 2} ${y - size / 2}) scale(${size / 24})` });
}
/** The preview shows switches as on and sliders at 60 %. */
const iconOf = (c: Control) => (c.type === "switch" && ICONS[c.icon + "-on"] ? c.icon + "-on" : c.icon) || DEFAULT_ICONS[c.type];
/** An example of the state. The page does not know the real one. */
function sampleState(c: Control, short = false): string {
  switch (c.type) {
    case "slider": return sample(c, short);
    case "switch": return t("common.on");
    case "select": return t("preview.option");
    case "text_select": return c.options[0] ?? t("info_card.text");
    case "date": return "12/31";
    case "time": return "07:45";
    case "datetime": return short ? "12/31" : "12/31 07:45";
    case "sensor": return c.unit === "" || c.unit === undefined ? "123" : "58" + (c.unit === "%" ? "%" : c.unit.startsWith("°") ? "°" : "");
    case "binary_sensor": return t("common.off");
    case "event": return short ? t("preview.minutes") : t("preview.press");
    case "device_tracker": return t("preview.at_home");
    case "weather": return "28°";
    default: return titleOf(c);
  }
}
/** Shown as it is, for a Color */
const SAMPLE_COLOR = "#ff9f1a";
const LEVEL = 0.6;
function sample(c: Slider, short = false) {
  if (!(c.max > c.min) || !(c.step > 0)) return "—";
  const value = c.min + Math.round(((c.max - c.min) * LEVEL) / c.step) * c.step;
  const number = String(+value.toFixed(2));
  if (!short) return number;
  return number + (c.unit === "%" ? "%" : c.unit.startsWith("°") ? "°" : "");
}
/** What the middle of a panel shows as a large number, with its unit */
function sampleNumber(c: Control): [value: string, unit: string] | undefined {
  if (c.type === "slider") return [sample(c), c.unit];
  if (c.type === "sensor") return c.unit ? ["58", c.unit] : ["123", ""];
  return c.type === "weather" ? ["28", "°"] : undefined;
}
/** What a panel shows below the icon. A switch shows its name, because its colour already tells the state. */
export const showState = (c: Control) => c.type !== "button" && c.type !== "plus_minus" && (c.show ?? (c.type === "switch" ? "name" : "state")) === "state";
export const titleOf = (c: Control) => c.name || ("entity" in c && c.entity) || TYPES[c.type];
/** Chinese characters are square, the others a bit more than half of that */
const textWidth = (s: string, size: number) => [...s].reduce((sum, char) => sum + (char > "\u2e80" ? 1 : 0.6) * size, 0);
export function fit(s: string, size: number, width: number) {
  if (textWidth(s, size) <= width) return s;
  while (s && textWidth(s + "…", size) > width) s = [...s].slice(0, -1).join("");
  return s + "…";
}
/** As the browser draws it, in the font of `.screen text` */
const pen = document.createElement("canvas").getContext("2d");
function drawnWidth(s: string, size: number) {
  if (!pen) return textWidth(s, size);
  pen.font = `600 ${size}px Barlow, system-ui, sans-serif`;
  return pen.measureText(s).width;
}
/** A number with its unit, in the middle as one group. As Canvas::set_number(). */
function numberWithUnit(x: number, y: number, size: number, fill: string, unitFill: string, value: string, unit: string, room: number) {
  let unitSize = 40;
  const widths = () => [drawnWidth(value, size), drawnWidth(unit, unitSize)] as const;
  if (widths()[0] + widths()[1] > room) { size = Math.min(size, 64); unitSize = 24; }
  const [width, unitWidth] = widths(), gap = unit ? size * 0.06 : 0, left = x - (width + gap + unitWidth) / 2;
  const dy = 0.355 * (size - unitSize) * (unit.startsWith("°") ? -1 : 1);
  return [text(left + width / 2, y, size, fill, value), ...(unit ? [text(left + width + gap + unitWidth / 2, y + dy, unitSize, unitFill, unit)] : [])];
}

/** Lines::THIN of LOOKS in knob_ui/theme.h: a line of 2 px between two parts */
const RING_R = 180, RING_W = 66, CENTER_R = 112, LINE = 2, FOCUS_W = 5;
const RING_MIDDLE = RING_R - RING_W / 2;

/** The line between two parts of the ring. As Canvas::seam(). */
function seam(angle: number) {
  const [x1, y1] = polar(angle, RING_R - RING_W - 1), [x2, y2] = polar(angle, RING_R + 1);
  return svg("line", { class: "seam", x1, y1, x2, y2, stroke: look().bg, "stroke-width": LINE });
}

/** One tick for each page or panel, at the bottom. As RingPage with Size::SMALL. */
function ticks(count: number, at: number, hue = -1) {
  const shown = Math.min(count, 10), first = Math.max(0, Math.min(at - 7, count - shown)), color = palette(hue).line;
  return Array.from({ length: count > 1 ? shown : 0 }, (_, i) => {
    const here = first + i === at, middle = 180 - (i - (shown - 1) / 2) * 9, width = here ? 6 : 3, start = Math.round(middle - width / 2);
    return arc(start, start + width, RING_R, here ? 16 : 10, here ? color : hue < 0 ? look().muted : tint(color, 0.6));
  });
}

export function drawPanel(p: Page, pan: Panel) {
  const root = svg("svg", { viewBox: "-6 -6 372 372", class: "screen preview", role: "img", "aria-label": t("preview.panel", { name: pan.name }) },
    svg("circle", { cx: C, cy: C, r: 184, fill: look().bg, stroke: "#6b737d", "stroke-width": 2 }));
  const problems = overlapping(pan);
  for (const c of pan.controls) {
    const colors = palette(hueOf(p, c)), on = c.type === "switch";
    const swatch = c.type === "color" && showState(c);
    const fill = on ? colors.active : isReadOnly(c) ? look().surface : colors.inactive, front = on ? colors.ink : look().text, line = on ? colors.ink : colors.line;
    const selected = c.id === store.view.control;
    const part = svg("g", { class: "part" + (selected ? " selected" : ""), "data-id": c.id });
    if (c.layout.type === "center") {
      part.append(svg("circle", { cx: C, cy: C, r: CENTER_R, fill: swatch ? SAMPLE_COLOR : fill }));
      const label = fit(showState(c) ? sampleState(c) : titleOf(c), 40, 180);
      if (c.type === "slider") {
        const y = C + CENTER_R - 2 * CENTER_R * LEVEL, x = Math.sqrt(CENTER_R ** 2 - (y - C) ** 2);
        part.append(svg("path", { d: `M${C - x} ${y}H${C + x}A${CENTER_R} ${CENTER_R} 0 ${+(LEVEL > 0.5)} 1 ${C - x} ${y}Z`, fill: colors.level }));
      }
      if (selected) part.append(svg("circle", { cx: C, cy: C, r: CENTER_R - FOCUS_W / 2, fill: "none", stroke: look().text, "stroke-width": FOCUS_W }));
      const number = showState(c) && sampleNumber(c);
      if (number) {
        part.append(glyph(iconOf(c), C, 138, 64, c.type === "slider" ? front : line), ...numberWithUnit(C, 206, 64, front, front, ...number, 170));
      } else if (swatch) {
        part.append(glyph(iconOf(c), C, C, 80, "#000"));
      } else if (c.type === "datetime" && showState(c)) {
        part.append(glyph(iconOf(c), C, 118, 56, line), text(C, 184, 40, front, "12/31"), text(C, 232, 40, front, "07:45"));
      } else {
        part.append(glyph(iconOf(c), C, 150, 80, c.type === "slider" ? front : line), text(C, 222, 40, front, label));
        if (c.type === "plus_minus") part.append(glyph("plus-minus-variant", C + 62, 120, 28, look().muted));
      }
    } else {
      const { angle, width } = c.layout, inset = selected ? FOCUS_W : 0, side = (inset / RING_MIDDLE) * (180 / Math.PI);
      const a = angle - width / 2 + side, b = angle + width / 2 - side;
      // A white part with a smaller one on top makes the outline, as on the device
      if (selected) part.append(arc(angle - width / 2, angle + width / 2, RING_R, RING_W, look().text));
      part.append(arc(a, b, RING_R - inset, RING_W - 2 * inset, fill));
      if (c.type === "slider") part.append(arc(a, a + (b - a) * LEVEL, RING_R - inset, RING_W - 2 * inset, colors.level));
      const [x, y] = polar(angle, RING_MIDDLE), color = c.type === "slider" ? front : line;
      const value = c.type === "plus_minus" ? "" : showState(c) ? sampleState(c, true) : titleOf(c);
      const w = textWidth(value, 24) + 4;
      const beside = Math.abs(Math.cos((angle * Math.PI) / 180)) > 0.7;
      const room = beside ? 228 * Math.sin((Math.min(width / 2, 90) * Math.PI) / 180) - 38 : 66;
      if (c.type === "plus_minus") part.append(glyph(iconOf(c), x, y - 12, 36, color), glyph("plus-minus-variant", x, y + 19, 22, look().muted));
      else if (swatch) {
        const dx = beside ? 17 : 0, dy = beside ? 0 : 17;
        part.append(glyph(iconOf(c), x - dx, y - dy, 32, line), svg("circle", { cx: x + dx, cy: y + dy, r: 10, fill: SAMPLE_COLOR, stroke: look().text, "stroke-width": 2 }));
      } else if (c.type === "datetime" && showState(c)) part.append(text(x, y - 14, 24, front, "12/31"), text(x, y + 14, 24, front, "07:45"));
      else if (!value || w > room) part.append(glyph(iconOf(c), x, y, 36, color));
      else if (beside) part.append(glyph(iconOf(c), x - (38 + w) / 2 + 16, y, 32, color), text(x + 19, y, 24, front, value));
      else part.append(glyph(iconOf(c), x, y - 17, 32, color), text(x, y + 17, 24, front, value));
    }
    if (problems.has(c.id) || controlError(c)) {
      const [x, y] = c.layout.type === "center" ? [C, 92] : polar(c.layout.angle - c.layout.width / 2 + 9, 128);
      part.append(svg("circle", { cx: x, cy: y, r: 11, fill: "#ffb020" }), text(x, y, 18, "#000", "!"));
    }
    root.append(part);
  }
  for (const { layout } of pan.controls) if (layout.type === "border") root.append(seam(layout.angle - layout.width / 2), seam(layout.angle + layout.width / 2));
  const count = p.panels.length;
  root.append(arc(150, 210, RING_R, RING_W + LINE, look().bg), arc(150, 210, RING_R, RING_W, look().surface), seam(150), seam(210),
    count > 1 ? glyph("home-variant", C, C + 135, 32, look().text) : glyph("home-variant", C, C + 146, 36, look().text), ...ticks(count, p.panels.indexOf(pan)));
  const chosen = control();
  if (chosen?.layout.type === "border") {
    for (const end of [-1, 1]) {
      const [x, y] = polar(chosen.layout.angle + (end * chosen.layout.width) / 2, RING_MIDDLE);
      root.append(svg("circle", { class: "grip", cx: x, cy: y, r: 11, "data-end": end }));
    }
  }
  return root;
}

/** Where Home Assistant has the value of a Slider */
const ATTRIBUTES: Record<Property, string> = { brightness: "brightness", saturation: "hs_color", color_temp: "color_temp_kelvin", temperature: "temperature",
  percentage: "percentage", position: "current_position", value: "" };
/** Where the device puts the state of the control. The same rules as Screens::info_items_(). */
export function automaticItems(p: Page): InfoItem[] {
  const item = (type: InfoItem["type"], y: number, size: number, width: number, height: number, rest: Partial<InfoItem>): InfoItem => ({ id: newId("i"), type, x: C, y: Math.round(y), width, height,
    size, hue: type === "icon" ? null : -1, icon: "", text: "", entity: "", attribute: "", unit: "", decimals: null, ...rest });
  const c = infoControl(p);
  if (!c) return [item("text", C, 40, 290, 48, { text: p.name })];
  const slider = c.type === "slider", name = titleOf(c), state = !["button", "plus_minus", "color"].includes(c.type), sub = state && name !== p.name;
  const height = (slider ? 96 : 40) * 0.72, gap = slider ? 20 : 18;
  let y = C - (92 + gap + height + (sub ? 44 : 0)) / 2;
  const out = [item("icon", y + 28, 56, 56, 56, { icon: iconOf(c), hue: c.hue }), item("text", y + 81, 24, 250, 30, { text: p.name })];
  y += 92 + gap + height / 2;
  if (slider) out.push(item("value", y, 96, 250, 96, { entity: c.entity, attribute: ATTRIBUTES[c.property], unit: c.unit, decimals: c.step % 1 ? 1 : 0 }));
  else if (state && "entity" in c) out.push(item("value", y, 40, 280, 48, { entity: c.entity, attribute: c.type === "sensor" ? c.attribute ?? "" : "" }));
  else out.push(item("text", y, 40, 280, 48, { text: name }));
  if (sub) out.push(item("text", y + height / 2 + 34, 24, 220, 30, { text: name }));
  return out;
}
const sampleOf = (item: InfoItem) => {
  const domain = item.entity.split(".")[0], unit = item.unit || (item.attribute === "brightness" ? "%" : "");
  return ["switch", "binary_sensor", "input_boolean"].includes(domain) || (["light", "fan"].includes(domain) && !item.attribute) ? { text: t("common.on"), unit: "" } : { text: "60", unit };
};
function drawItem(p: Page, item: InfoItem) {
  const color = palette(item.hue ?? hueOf(p)).line, selected = item.id === store.view.item, { x, y, size } = item;
  const icon = item.type === "icon", width = icon ? size : item.width, height = icon ? size : item.height;
  const part = svg("g", { class: "item" + (selected ? " selected" : ""), "data-item": item.id }, svg("rect", { x: x - width / 2, y: y - height / 2, width, height, fill: "transparent" }));
  if (icon) part.append(glyph(item.icon, x, y, size, color));
  else if (item.type === "value" && size >= 52) {
    const { text: number, unit } = sampleOf(item);
    part.append(...numberWithUnit(x, y, size, color, look().muted, number, unit, item.width));
  } else {
    const value = item.type === "text" ? item.text : sampleOf(item).text + sampleOf(item).unit, line = size * 1.25;
    const lines: string[] = [];
    let rest = value;
    for (let left = Math.max(1, Math.floor(height / line)); left > 0 && rest; left--) {
      const chars = [...rest];
      let n = chars.length;
      while (n > 1 && textWidth(chars.slice(0, n).join(""), size) > width) n--;
      lines.push(left === 1 ? fit(rest, size, width) : chars.slice(0, n).join(""));
      rest = chars.slice(n).join("");
    }
    lines.forEach((words, i) => part.append(text(x, y + (i - (lines.length - 1) / 2) * line, size, color, words)));
  }
  if (selected) {
    part.append(svg("rect", { class: "frame", x: x - width / 2, y: y - height / 2, width, height }));
    for (const [cx, cy] of [[-1, -1], [1, -1], [-1, 1], [1, 1]])
      part.append(svg("circle", { class: "grip corner", cx: x + (cx * width) / 2, cy: y + (cy * height) / 2, r: 8, "data-corner": `${cx},${cy}` }));
  }
  if (itemError(item)) part.append(svg("circle", { cx: x - width / 2, cy: y - height / 2, r: 11, fill: "#ffb020" }), text(x - width / 2, y - height / 2, 18, "#000", "!"));
  return part;
}

export function drawInfoCard(p: Page) {
  const root = svg("svg", { viewBox: "-6 -6 372 372", class: "screen preview", role: "img", "aria-label": t("preview.info_card") },
    svg("circle", { cx: C, cy: C, r: 184, fill: look().bg, stroke: "#6b737d", "stroke-width": 2 }),
    svg("circle", { cx: C, cy: C, r: 180, fill: palette(hueOf(p)).inactive }));
  const c = infoControl(p);
  if (p.info_items) {
    // The selected one last, so that its frame is not covered
    const order = [...p.info_items].sort((a, b) => +(a.id === store.view.item) - +(b.id === store.view.item));
    root.append(...order.map((item) => drawItem(p, item)));
  } else if (c) {
    // The same rules as container_info_card_ in ui.cpp
    const slider = c.type === "slider", name = titleOf(c), state = !["button", "plus_minus", "color"].includes(c.type), sub = state && name !== p.name;
    const height = (slider ? 96 : 40) * 0.72, gap = slider ? 20 : 18;
    let y = C - (92 + gap + height + (sub ? 44 : 0)) / 2;
    root.append(glyph(iconOf(c), C, y + 28, 56, palette(hueOf(p, c)).line), text(C, y + 81, 24, look().muted, fit(p.name, 24, 250)));
    y += 92 + gap + height / 2;
    if (slider) root.append(...numberWithUnit(C, y, 96, look().text, look().muted, sample(c), c.unit, 250));
    else root.append(text(C, y, 40, look().text, fit(state ? sampleState(c) : name, 40, 290)));
    if (sub) root.append(text(C, y + height / 2 + 34, 24, look().muted, fit(name, 24, 220)));
  } else root.append(text(C, C, 40, look().text, fit(p.name, 40, 290)));
  root.append(...ticks(store.config.pages.length, store.config.pages.indexOf(p), store.config.theme.home_hue ?? -1));
  return root;
}
const infoControl = (p: Page): Control | undefined => controlsOf(p).find((c) => c.id === p.info_control) || mainControl(p.panels[0]);
