// Shapes of the round screen, in its own pixels (360 x 360)
import { t } from "./i18n";
import { svg } from "./dom";

export const C = 180;
export const WHITE = "#fff", GREY = "#b4bac2", BLUE = "#3698fa", TRACK = "#264564";

export type Shapes = (SVGElement | false | null | undefined)[];

/** A point at an angle, clockwise from the top */
export const polar = (angle: number, r: number) =>
  [C + r * Math.sin((angle * Math.PI) / 180), C - r * Math.cos((angle * Math.PI) / 180)] as const;

export function arc(start: number, end: number, outer: number, width: number, stroke: string) {
  const r = outer - width / 2, [x0, y0] = polar(start, r), [x1, y1] = polar(end, r);
  return svg("path", { d: `M${x0} ${y0}A${r} ${r} 0 ${+(end - start > 180)} 1 ${x1} ${y1}`, fill: "none", stroke, "stroke-width": width });
}

export const text = (x: number, y: number, size: number, fill: string, value: string) =>
  svg("text", { x, y, "font-size": size, fill }, document.createTextNode(value));

/** The empty ring at the edge */
export const track = () => svg("circle", { cx: C, cy: C, r: 162, fill: "none", stroke: TRACK, "stroke-width": 32 });
export const pointer = (degrees: number) => arc(degrees - 4, degrees + 4, 178, 46, WHITE);
export const bigText = (value: string) => text(C, 162, 96, WHITE, value);
export const middleText = (value: string) => text(C, C, 24, WHITE, value);
export const leftAndRight = (left: number, right: number) =>
  [text(C - 60, 236, 24, WHITE, t("hardware_test.knob.left_count", { count: left })), text(C + 60, 236, 24, WHITE, t("hardware_test.knob.right_count", { count: right }))];
