// How long the device takes for each picture, as in the frame time graphs of games
import { $, h, svg } from "../common/dom";
import type { FrameTimes, Library } from "./api";

const PARTS = { draw: "繪製", send: "傳送到螢幕", wait: "等螢幕更新", other: "其他" };
type Part = keyof typeof PARTS;
type Picture = Record<Part, number> & { first: boolean };  // ms

const SHOWN = 100;
const REST_MS = 100;  // longer without a picture: nothing moved
const WIDTH = 300, HEIGHT = 96, TOP = 6, BAR = WIDTH / SHOWN;

let pictures: Picture[] = [], last = -1;

/** After a rest, the time since the picture before says nothing */
function toPicture([other, draw, wait, send]: FrameTimes): Picture {
  const first = other > REST_MS * 1000;
  return { draw: draw / 1000, send: send / 1000, wait: wait / 1000, other: first ? 0 : other / 1000, first };
}
const total = ({ draw, send, wait, other }: Picture) => draw + send + wait + other;
const average = (values: number[]) => values.reduce((sum, value) => sum + value, 0) / (values.length || 1);
const ms = (value: number) => value.toFixed(value < 10 ? 1 : 0);

/** The pictures of the newest movement, up to one second of it */
function newestMovement(): Picture[] {
  const newest: Picture[] = [];
  let time = 0;
  for (const picture of [...pictures].reverse()) {
    if (picture.first || time > 1000) break;  // the first one has no picture before it, so it is not in the fps
    newest.push(picture);
    time += total(picture);
  }
  return newest;
}

function drawChart(refresh: number) {
  const highest = Math.min(100, Math.max(refresh * 2.4, ...pictures.map(total)));
  const y = (value: number) => TOP + (HEIGHT - TOP) * (1 - Math.min(value, highest) / highest);
  const start = SHOWN - pictures.length;
  $("library-frames-chart").replaceChildren(
    ...pictures.map((picture, i) => {
      let below = 0;
      return svg("g", { "data-index": i },
        ...(Object.keys(PARTS) as Part[]).map((part) => {
          const from = y(below), to = y(below += picture[part]);
          return svg("rect", { class: `part-${part}`, x: (start + i) * BAR, y: to, width: BAR - 0.6, height: Math.max(0, from - to) });
        }),
        svg("rect", { class: "hit", x: (start + i) * BAR, y: 0, width: BAR, height: HEIGHT }));
    }),
    // One and two pictures of the screen
    ...[1, 2].flatMap((count) => {
      const label = svg("text", { x: 2, y: y(refresh * count) - 2 });
      label.textContent = `${Math.round(1000 / (refresh * count))} fps`;
      return [svg("line", { x1: 0, x2: WIDTH, y1: y(refresh * count), y2: y(refresh * count) }), label];
    }));
}

function describe(picture: Picture) {
  return `${ms(total(picture))} ms：${(Object.keys(PARTS) as Part[]).map((part) => `${PARTS[part]} ${ms(picture[part])}`).join("、")}`;
}

export function buildFrames(change: (measure: boolean) => void) {
  const chart = svg("svg", { id: "library-frames-chart", viewBox: `0 0 ${WIDTH} ${HEIGHT}`, role: "img", "aria-label": "每張畫面花的時間" });
  chart.addEventListener("pointermove", (event) => {
    const index = (event.target as Element).closest("g")?.getAttribute("data-index");
    if (index && pictures[Number(index)]) $("library-frames-one").textContent = `這一張 ${describe(pictures[Number(index)])}`;
  });
  chart.addEventListener("pointerleave", () => { $("library-frames-one").textContent = ""; });
  return [
    h("label.check", {}, h("input", { type: "checkbox", id: "library-measure", onchange: (event: Event) => change((event.target as HTMLInputElement).checked) }),
      "顯示 fps 和每張畫面的時間"),
    h("div", { id: "library-frames", hidden: true },
      h("p", {}, h("strong", { id: "library-fps" }), " ", h("span.muted.small", { id: "library-frames-summary" })),
      chart,
      h("ul", { id: "library-frames-legend" }, (Object.keys(PARTS) as Part[]).map((part) =>
        h("li", {}, h(`i.part-${part}`, {}), PARTS[part], " ", h("span.muted", { id: `library-frames-${part}` })))),
      h("p.small", { id: "library-frames-one" }),
      h("p.muted.small", {}, "一條是一張畫面，越高越慢，最新的在右邊。沒有東西在動時不會更新，數字是最近一次動畫的平均。取消下面的「在這裡顯示裝置的畫面」會比較準。")),
  ];
}

export function updateFrames({ measure, frames }: Library) {
  $<HTMLInputElement>("library-measure").checked = measure;
  $("library-frames").hidden = !measure;
  if (!measure) {
    pictures = [];
    last = -1;
    return;
  }
  if (!frames) {
    $("library-fps").textContent = "這塊板子沒有提供";
    return;
  }
  if (frames.last === last) return;
  const isNew = last < 0 || frames.last < last;  // or the device was started again
  if (isNew) pictures = [];
  pictures.push(...frames.times.slice(isNew ? 0 : -(frames.last - last)).map(toPicture));
  pictures = pictures.slice(-SHOWN);
  last = frames.last;

  const movement = newestMovement();
  if (movement.length) {
    const times = movement.map(total);
    $("library-fps").textContent = `${Math.round(1000 / average(times))} fps`;
    $("library-frames-summary").textContent = `平均 ${ms(average(times))} ms，最慢 ${ms(Math.max(...times))} ms`;
    for (const part of Object.keys(PARTS) as Part[])
      $(`library-frames-${part}`).textContent = `${ms(average(movement.map((picture) => picture[part])))} ms`;
  } else if (!$("library-fps").textContent) {
    $("library-fps").textContent = "轉動旋鈕開始測量";
  }
  drawChart(frames.refresh_us > 0 ? frames.refresh_us / 1000 : 1000 / 60);
}
