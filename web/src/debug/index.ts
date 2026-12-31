// The debug menu, for every part of the page. The device decides what is shown, so every open page and the device agree.
import { t } from "../common/i18n";
import { $, h, saveFile } from "../common/dom";
import { type Command, type Debug, type Monitor, readDebug, readRecording, sendDebug } from "./api";
import { copyScreen, timeName } from "./copy";
import "./style.css";

const SHOWN: Record<keyof Monitor, string> = { fps: "FPS", chart: t("debug.performance.chart"), cpu: t("debug.performance.cpu") };
const PARTS = { draw: t("debug.performance.draw"), send: t("debug.performance.send"), wait: t("debug.performance.wait"), other: t("debug.performance.other") };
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
  const note = h("p.paused-note", { role: "status", hidden: !isMeasuring() }, h("strong", {}, t("debug.paused.title")),
    t("debug.paused.description"));
  onMeasuring(() => { note.hidden = !isMeasuring(); });
  return note;
}

async function read() {
  try {
    const answer = await readDebug();
    if (!sending) debug = answer;
    $("debug-message").textContent = "";
  } catch {
    $("debug-message").textContent = t("common.reconnecting");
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
  if (failed) $("debug-message").textContent = t("common.not_received");
}

async function saveRecording() {
  try {
    saveFile(`knobremote-performance-${timeName()}.json`, await readRecording());
  } catch {
    $("debug-record-state").textContent = t("debug.recording.no_result");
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
  $("debug-open").textContent = recording === "running" ? t("debug.status.recording") : redraw ? t("debug.status.redrawing") : monitor.fps ? t("debug.status.showing_fps") : t("debug.title");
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
  $("debug-drawing-text").textContent = pictures > 0 ? t("debug.performance.drawing", { count: pictures }) : t("debug.performance.not_drawing");
  $("debug-screen").hidden = !monitor.fps;
  $("debug-refresh").textContent = refresh ? t("debug.performance.refresh", { ms: ms(refresh) }) : t("debug.performance.no_refresh_signal");
  const percent = tearing?.pictures ? ` (${(tearing.torn / tearing.pictures * 100).toFixed(1)}%)` : "";
  $("debug-tearing").textContent = refresh && tearing
    ? t("debug.performance.tearing", { torn: tearing.torn, pictures: tearing.pictures, percent })
    : t("debug.performance.tearing_unknown");
  $("debug-frames").hidden = !monitor.chart;
  $("debug-cpu-note").hidden = !monitor.cpu;
  for (const part of Object.keys(PARTS) as Part[])
    $(`debug-frames-${part}`).textContent = movement ? `${ms(movement[part])} ms` : "";
  $("debug-frames-summary").textContent = movement
    ? t("debug.performance.summary", { fps: Math.round(1e6 / (movement.busy + movement.idle)), average: ms(movement.busy), longest: ms(movement.longest), pictures: movement.pictures })
    : t("debug.performance.measuring");
  $("debug-touch-rate").hidden = !monitor.fps;
  $("debug-touch-rate").textContent = touchRate ? t("debug.performance.touch_rate", { count: touchRate }) : t("debug.performance.touch_rate_hint");

  if (recording !== "running") recordingSince = 0;
  else recordingSince ||= Date.now();
  $<HTMLButtonElement>("debug-record").disabled = !screen;
  $("debug-record").textContent = recordingSince ? t("debug.recording.stop") : t("debug.recording.start", { seconds: RECORD_S });
  $("debug-record-save").hidden = recording !== "done";
  const left = Math.max(0, Math.ceil(RECORD_S - (Date.now() - recordingSince) / 1000));
  $("debug-record-state").textContent = {
    none: t("debug.recording.description"),
    running: t("debug.recording.running", { seconds: left }),
    done: t("debug.recording.done"),
    failed: t("debug.recording.no_memory"),
  }[recording];
}

function build() {
  $("debug").append(
    h("button", { id: "debug-open", "aria-expanded": "false", "aria-controls": "debug-menu", onclick: () => toggle() }, t("debug.title")),
    h("div.card", { id: "debug-menu", hidden: true },
      h("p.bad.small", { id: "debug-message", role: "status" }),
      h("p.muted.small", { id: "debug-missing" }, t("debug.not_available")),
      h("h3", {}, t("common.device_screen")),
      h("div.actions", {}, h("button", { id: "debug-copy", onclick: () => { if (debug?.screen) copyScreen(debug.screen); } }, t("debug.copy.button"))),
      h("p.small", { id: "debug-copy-state", role: "status" }),
      h("div", { id: "debug-picture", hidden: true }),
      h("h3", {}, t("debug.performance.title")),
      Object.entries(SHOWN).map(([key, name]) => h("label.check", {},
        h("input", { type: "checkbox", id: `debug-${key}`, onchange: () => send({ monitor: { [key]: input(key).checked } }) }), name)),
      h("p.muted.small", {}, t("debug.performance.description")),
      h("p.small", { id: "debug-drawing", role: "status" }, h("i", {}), h("span", { id: "debug-drawing-text" })),
      h("div", { id: "debug-screen" },
        h("p.small", { id: "debug-refresh" }), h("p.small", { id: "debug-tearing" }),
        h("details", {}, h("summary.small", {}, t("debug.performance.tearing_help_title")),
          h("p.muted.small", {}, t("debug.performance.tearing_help")))),
      h("label.check", {}, h("input", { type: "checkbox", id: "debug-redraw", onchange: () => send({ redraw: input("redraw").checked }) }), t("debug.performance.redraw")),
      h("p.muted.small", {}, t("debug.performance.redraw_description")),
      h("div", { id: "debug-frames" },
        h("p.small", { id: "debug-frames-summary" }),
        h("ul", { id: "debug-frames-legend" }, Object.entries(PARTS).map(([part, name]) =>
          h("li", {}, h(`i.part-${part}`, {}), name, " ", h("span.muted", { id: `debug-frames-${part}` })))),
        h("details", {}, h("summary.small", {}, t("debug.performance.chart_help_title")),
          h("p.muted.small", {}, t("debug.performance.chart_help")))),
      h("p.muted.small", { id: "debug-cpu-note" }, h("i.cpu-0", {}), t("debug.performance.core_0"), h("i.cpu-1", {}), t("debug.performance.core_1")),
      h("p.small", { id: "debug-touch-rate" }),
      h("h3", {}, t("debug.recording.title")),
      h("div.actions", {},
        h("button", { id: "debug-record", onclick: () => send({ record: recordingSince ? 0 : RECORD_S }) }),
        h("button", { id: "debug-record-save", onclick: saveRecording }, t("debug.recording.export"))),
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
