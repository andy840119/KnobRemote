// The voltage of the battery from full to empty, as the calibration has measured it
import { h, svg } from "../../common/dom";
import { t } from "../../common/i18n";

const WIDTH = 480, HEIGHT = 200, LEFT = 44, RIGHT = 14, TOP = 12, BOTTOM = 26;

export function drawCurve(mv: number[]) {
  const top = Math.ceil(mv[0] / 200) * 200, bottom = Math.floor(mv[mv.length - 1] / 200) * 200;
  const x = (i: number) => LEFT + (i / (mv.length - 1)) * (WIDTH - LEFT - RIGHT), y = (value: number) => TOP + ((top - value) / (top - bottom)) * (HEIGHT - TOP - BOTTOM);
  const percent = (i: number) => 100 - Math.round((i / (mv.length - 1)) * 100);
  const label = (at: [number, number], anchor: string, text: string) => svg("text", { x: at[0], y: at[1], "text-anchor": anchor }, text);
  const lines: SVGElement[] = [];
  for (let value = bottom; value <= top; value += 200)
    lines.push(svg("line", { x1: LEFT, x2: WIDTH - RIGHT, y1: y(value), y2: y(value) }), label([LEFT - 8, y(value) + 4], "end", `${(value / 1000).toFixed(1)} V`));
  for (const i of [0, 0.25, 0.5, 0.75, 1].map((part) => part * (mv.length - 1))) lines.push(label([x(i), HEIGHT - 6], i ? "middle" : "start", `${percent(i)}%`));
  const mark = svg("circle", { r: 4 }), note = h("p.muted.small", {}, t("hardware_test.battery.curve_description"));
  const show = (i: number) => {
    mark.setAttribute("cx", String(x(i)));
    mark.setAttribute("cy", String(y(mv[i])));
    note.textContent = t("hardware_test.battery.curve_point", { percent: percent(i), volts: (mv[i] / 1000).toFixed(2) });
  };
  show(0);
  note.textContent = t("hardware_test.battery.curve_description");
  const picture = svg("svg", { viewBox: `0 0 ${WIDTH} ${HEIGHT}`, class: "curve", role: "img", "aria-label": t("hardware_test.battery.curve") },
    ...lines, svg("polyline", { points: mv.map((value, i) => `${x(i)},${y(value)}`).join(" ") }), mark);
  picture.addEventListener("pointermove", (event) => {
    const box = picture.getBoundingClientRect(), part = ((event as PointerEvent).clientX - box.left) / box.width * WIDTH;
    show(Math.min(mv.length - 1, Math.max(0, Math.round((part - LEFT) / (WIDTH - LEFT - RIGHT) * (mv.length - 1)))));
  });
  return [picture, note];
}
