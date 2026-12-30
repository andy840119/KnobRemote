// The debug menu, for every part of the page. The device decides what is shown, so every open page and the device agree.
import { t } from "../common/i18n";
import { $, h, saveFile } from "../common/dom";
import { type Command, type Debug, type Monitor, readDebug, readRecording, sendDebug } from "./api";
import { copyScreen, timeName } from "./copy";
import "./style.css";

const SHOWN: Record<keyof Monitor, string> = { fps: "FPS", chart: t("每張畫面的時間"), cpu: t("CPU 使用率") };
const PARTS = { draw: t("繪製"), send: t("傳送到螢幕"), wait: t("等螢幕更新"), other: t("其他") };
type Part = keyof typeof PARTS;

const POLL_MS = 1000;
const RECORD_S = 30;
let debug: Debug | null = null;
let recordingSince = 0;  // 0: not recording
let sending = 0;

const input = (key: string) => $<HTMLInputElement>(`debug-${key}`);
const ms = (us: number) => (us / 1000).toFixed(us < 10000 ? 1 : 0);
const isOpen = () => !$("debug-menu").hidden;

/** While this is true, other parts of the page do not load the picture of the device, because sending it takes time */
export const isMeasuring = () => !!debug && (debug.monitor.fps || debug.redraw || debug.recording === "running");
const listeners: (() => void)[] = [];
let wasMeasuring = false;
export const onMeasuring = (changed: () => void) => { listeners.push(changed); };

/** Covers a picture of the device while it is not updated. Goes into an element with the class `device-picture`. */
export function pausedNote() {
  const note = h("p.paused-note", { role: "status", hidden: !isMeasuring() }, h("strong", {}, t("預覽已暫停")),
    t("FPS 計數器、持續重畫或錄製開啟時，這裡不會更新。請看裝置，或在右上角的 Debug 關閉。"));
  onMeasuring(() => { note.hidden = !isMeasuring(); });
  return note;
}

async function read() {
  try {
    const answer = await readDebug();
    if (!sending) debug = answer;
    $("debug-message").textContent = "";
  } catch {
    $("debug-message").textContent = t("連不上裝置，正在重試");
  }
  draw();
}
async function poll() {
  if (isMeasuring()) await read();  // or else there is nothing new
  setTimeout(poll, POLL_MS);
}

async function send(command: Command) {
  sending++;
  let failed = false;
  try {
    await sendDebug(command);
  } catch {
    failed = true;
  }
  sending--;
  await read();
  if (failed) $("debug-message").textContent = t("裝置沒有收到，請再試一次");
}

async function saveRecording() {
  try {
    saveFile(`knobremote-performance-${timeName()}.json`, await readRecording());
  } catch {
    $("debug-record-state").textContent = t("沒有收到錄製結果，請再試一次。");
  }
}

function draw() {
  if (!debug) return;
  if (wasMeasuring !== isMeasuring()) {
    wasMeasuring = !wasMeasuring;
    for (const changed of listeners) changed();
  }
  const { screen, monitor, redraw, recording, measured } = debug;
  const { pictures = 0, refresh = 0, tearing, movement, touch_rate: touchRate } = measured ?? {};
  $("debug-open").classList.toggle("active", isMeasuring());
  $("debug-open").textContent = recording === "running" ? t("Debug：錄製中") : redraw ? t("Debug：持續重畫中") : monitor.fps ? t("Debug：顯示 FPS 中") : "Debug";
  $("debug-missing").hidden = !!screen;
  $<HTMLButtonElement>("debug-copy").disabled = !screen;

  for (const key of Object.keys(SHOWN) as (keyof Monitor)[]) {
    input(key).checked = monitor[key];
    input(key).disabled = !screen || (key !== "fps" && !monitor.fps);
  }
  input("redraw").checked = redraw;
  input("redraw").disabled = !screen;
  $("debug-drawing").hidden = !isMeasuring();
  $("debug-drawing").classList.toggle("active", pictures > 0);
  $("debug-drawing-text").textContent = pictures > 0 ? t`正在繪製，最近 1 秒畫了 ${pictures} 張` : t("沒有在繪製");
  $("debug-screen").hidden = !monitor.fps;
  $("debug-refresh").textContent = refresh ? t`螢幕更新：每 ${ms(refresh)} ms` : t("螢幕更新：沒有更新訊號");
  const percent = tearing?.pictures ? ` (${(tearing.torn / tearing.pictures * 100).toFixed(1)}%)` : "";
  $("debug-tearing").textContent = refresh && tearing
    ? t`可能撕裂：${tearing.torn} / ${tearing.pictures} 張${percent}`
    : t("可能撕裂：無法推算");
  $("debug-frames").hidden = !monitor.chart;
  $("debug-cpu-note").hidden = !monitor.cpu;
  for (const part of Object.keys(PARTS) as Part[])
    $(`debug-frames-${part}`).textContent = movement ? `${ms(movement[part])} ms` : "";
  $("debug-frames-summary").textContent = movement
    ? t`${Math.round(1e6 / (movement.busy + movement.idle))} fps，每張平均花 ${ms(movement.busy)} ms，最慢 ${ms(movement.longest)} ms，共 ${movement.pictures} 張`
    : t("測量中。");
  $("debug-touch-rate").hidden = !monitor.fps;
  $("debug-touch-rate").textContent = touchRate ? t`觸控：上次滑動時，每秒回報 ${touchRate} 次` : t("觸控：在裝置上滑動一下，這裡會顯示每秒回報幾次");

  if (recording !== "running") recordingSince = 0;
  else recordingSince ||= Date.now();
  $<HTMLButtonElement>("debug-record").disabled = !screen;
  $("debug-record").textContent = recordingSince ? t("停止錄製") : t`錄製 ${RECORD_S} 秒`;
  $("debug-record-save").hidden = recording !== "done";
  const left = Math.max(0, Math.ceil(RECORD_S - (Date.now() - recordingSince) / 1000));
  $("debug-record-state").textContent = {
    none: t("記下每張畫面的時間、CPU 使用率和你的操作。沒有勾選 FPS 也能錄，錄到的是平常使用的速度。"),
    running: t`錄製中，剩 ${left} 秒。請操作裝置。`,
    done: t("錄製完成。結果留在裝置上，直到下一次錄製或重新開機。"),
    failed: t("裝置的記憶體不夠，無法錄製。"),
  }[recording];
}

function build() {
  $("debug").append(
    h("button", { id: "debug-open", "aria-expanded": "false", "aria-controls": "debug-menu", onclick: () => toggle() }, "Debug"),
    h("div.card", { id: "debug-menu", hidden: true },
      h("p.bad.small", { id: "debug-message", role: "status" }),
      h("p.muted.small", { id: "debug-missing" }, t("這塊板子沒有提供這些工具。")),
      h("h3", {}, t("裝置的畫面")),
      h("div.actions", {}, h("button", { id: "debug-copy", onclick: () => { if (debug?.screen) copyScreen(debug.screen); } }, t("複製裝置畫面"))),
      h("p.small", { id: "debug-copy-state", role: "status" }),
      h("div", { id: "debug-picture", hidden: true }),
      h("h3", {}, t("在裝置上顯示效能")),
      Object.entries(SHOWN).map(([key, name]) => h("label.check", {},
        h("input", { type: "checkbox", id: `debug-${key}`, onchange: () => send({ monitor: { [key]: input(key).checked } }) }), name)),
      h("p.muted.small", {}, t("裝置上的綠點亮著代表正在繪製，灰色圓圈代表畫面沒有更新。測量時，網頁上的即時畫面會暫停。")),
      h("p.small", { id: "debug-drawing", role: "status" }, h("i", {}), h("span", { id: "debug-drawing-text" })),
      h("div", { id: "debug-screen" },
        h("p.small", { id: "debug-refresh" }), h("p.small", { id: "debug-tearing" }),
        h("details", {}, h("summary.small", {}, t("什麼是可能撕裂")),
          h("p.muted.small", {}, t("裝置用時間推算的：螢幕讀到一半時，畫面剛好被改掉。改了設定就重新計算。如果是 0 但仍看到線條，原因就不是撕裂。")))),
      h("label.check", {}, h("input", { type: "checkbox", id: "debug-redraw", onchange: () => send({ redraw: input("redraw").checked }) }), t("持續重畫整個畫面")),
      h("p.muted.small", {}, t("測出最快能到幾 fps。平常只重畫有變化的地方，要檢查畫面有沒有多餘的更新時請不要勾。")),
      h("div", { id: "debug-frames" },
        h("p.small", { id: "debug-frames-summary" }),
        h("ul", { id: "debug-frames-legend" }, Object.entries(PARTS).map(([part, name]) =>
          h("li", {}, h(`i.part-${part}`, {}), name, " ", h("span.muted", { id: `debug-frames-${part}` })))),
        h("details", {}, h("summary.small", {}, t("怎麼看裝置上的圖表")),
          h("p.muted.small", {}, t("圖表在裝置畫面的下半部，被蓋住的地方一樣能操作。一條是一張畫面，越高越慢，從左邊開始畫，到底後再從左邊蓋過去。兩條虛線是 60 和 30 fps，白點是你的操作，灰色直線是停下來後的第一張。白色數字是圖表裡的平均，灰色是最慢，單位是 ms；裝置會一邊傳送一邊畫下一張，所以加起來可以比每張的時間長，圖表只畫出真正多花的時間。slow 是慢於 30 fps 的張數，KB 是平均每張傳送的資料。")))),
      h("p.muted.small", { id: "debug-cpu-note" }, h("i.cpu-0", {}), t("核心 0（Wi-Fi 等） "), h("i.cpu-1", {}), t("核心 1（畫面）")),
      h("p.small", { id: "debug-touch-rate" }),
      h("h3", {}, t("錄製效能")),
      h("div.actions", {},
        h("button", { id: "debug-record", onclick: () => send({ record: recordingSince ? 0 : RECORD_S }) }),
        h("button", { id: "debug-record-save", onclick: saveRecording }, t("匯出錄製結果"))),
      h("p.muted.small", { id: "debug-record-state", role: "status" })));
}

/** It stays open while the person uses the rest of the page */
function toggle(open = !isOpen()) {
  $("debug-menu").hidden = !open;
  $("debug-open").setAttribute("aria-expanded", String(open));
  if (open) read();
}

export const openDebug = () => toggle(true);

export function startDebug() {
  build();
  document.addEventListener("keydown", (event) => {
    if (event.key !== "Escape" || !isOpen()) return;
    toggle(false);
    $("debug-open").focus();
  });
  read().then(poll);
}
