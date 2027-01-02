// One section for each test, chosen in the list. The device decides which one is shown, so every open page and the device agree.
import { t } from "../common/i18n";
import { isCalibrating, readState, sendCommand, type State, type Tab } from "./api";
import { DEMO } from "../common/demo";
import { $, choices, saveFile, svg } from "../common/dom";
import { C, GREY, text } from "../common/drawing";
import { isMeasuring, onMeasuring, pausedNote } from "../debug";
import { addEvent, clearLog, logText, remark, trimLog } from "./log";
import { page, send } from "./page";
import "./style.css";
import { TESTS } from "./tests";
import { contactReport } from "./tests/knob";

const POLL_MS = 250;
const MEASURING_POLL_MS = 1000;  // disturbs the device less
const tests = Object.values(TESTS);
let seen = 0;  // the number of the newest event
let run = 0;   // counts the starts, so that an answer for an ended test is not used
let running = false;
let drawnTab: Tab | undefined;  // on the picture of the device

function receive(state: State) {
  page.state = state;
  page.message = "";
  if (state.events[state.events.length - 1][0] < seen) {
    // The device counts from 1 again
    remark(t("hardware_test.log.restarted"));
    seen = 0;
    for (const test of tests) test.restarted?.();
  }
  const news = state.events.filter(([id]) => id > seen);
  if (seen && news.length && news[0][0] > seen + 1) remark(t("hardware_test.log.events_missing"));
  for (const event of news) {
    addEvent(event);
    seen = event[0];
    for (const test of tests) test.event?.(event);
  }
  trimLog();
  for (const test of tests) test.update?.(state, news.length > 0);
}

async function poll(id: number) {
  if (!running || id !== run) return;
  try {
    const state = await readState();
    if (!running || id !== run) return;
    if (!state.active) {
      end(t(isCalibrating(page.state) ? "hardware_test.battery.ended" : "hardware_test.ended_by_device"));
      return;
    }
    receive(state);
  } catch {
    page.message = t("common.reconnecting");
  }
  draw();
  setTimeout(() => poll(id), isMeasuring() ? MEASURING_POLL_MS : POLL_MS);
}

/** `tab` is the test to begin with. While a calibration runs, the device stays there. */
async function start(tab?: Tab) {
  const id = ++run;
  running = true;
  seen = 0;
  page.state = null;
  page.message = "";
  clearLog();
  for (const test of tests) test.started?.();
  draw();
  try {
    await sendCommand("start");
    if (tab) await sendCommand(`show ${tab}`);
    poll(id);
  } catch {
    if (id === run) end(t("common.disconnected"));
  }
}

/** Back to the start button, with a message about why */
function end(message = "") {
  running = false;
  page.message = message;
  draw();
}

function stop() {
  if (running) sendCommand("stop").catch(() => {});  // the device also ends by itself after 10 seconds
  end();
}

function drawScreen(s: State | null) {
  return svg("svg", { viewBox: "-6 -6 372 372", class: "screen", role: "img", "aria-label": t("common.device_screen") },
    svg("circle", { cx: C, cy: C, r: 184, fill: "#000", stroke: "#6b737d", "stroke-width": 2 }),
    ...(s ? [...TESTS[s.tab].picture(s), s.tab !== "display" && text(C, 82, 24, GREY, TESTS[s.tab].name)] : []));
}

function drawLog(tab: Tab) {
  const kinds = TESTS[tab].log;
  $("log-area").hidden = !kinds;
  $("log-note").hidden = tab !== "knob";
  if (!kinds) return;
  const log = $("log"), atEnd = log.scrollHeight - log.scrollTop - log.clientHeight < 40;
  log.textContent = logText(kinds) || t("hardware_test.log.empty");
  if (atEnd) log.scrollTop = log.scrollHeight;
}

function draw() {
  const s = page.state;
  $("test-intro").hidden = running;
  $("test-running").hidden = !running;
  $("test-end-message").hidden = !page.message;
  $("test-end-message").textContent = $("test-message").textContent = page.message;
  if (!isMeasuring() || s?.tab !== drawnTab) $("dial").replaceChildren(drawScreen(s));
  drawnTab = s?.tab;
  if (!s) return;
  const names = Object.fromEntries(s.tabs.map((tab) => [tab, TESTS[tab].name])) as Partial<Record<Tab, string>>;
  choices("test-tabs", names, s.tab, (tab) => send(`show ${tab}`), "tab");
  const calibrating = isCalibrating(s);
  for (const button of $("test-tabs").querySelectorAll("button")) button.disabled = calibrating && button.dataset.key !== s.tab;
  $("test-stop").hidden = calibrating;  // only its own button ends it
  $("test-note").textContent = t(calibrating ? "hardware_test.battery.calibrating_description" : "hardware_test.running_description");
  $("test-panel").setAttribute("aria-label", TESTS[s.tab].name);
  for (const part of document.querySelectorAll<HTMLElement>("[data-tab]")) part.hidden = part.dataset.tab !== s.tab;
  for (const test of tests) test.draw?.(s);
  drawLog(s.tab);
}

function report() {
  const s = page.state;
  return [s ? t("hardware_test.log.report_counts", { right: s.right, left: s.left }) : "", ...contactReport(), logText()].join("\n") + "\n";
}

/** Once, before the others */
export function setupTests() {
  page.redraw = draw;
  $("dial-area").append(pausedNote());
  onMeasuring(draw);
  for (const test of tests) test.setup?.();
  $("download").onclick = () => saveFile("knobremote-test.txt", new Blob([report()], { type: "text/plain" }));
  $("test-stop").onclick = stop;
  const button = $<HTMLButtonElement>("test-start");
  button.onclick = () => start();
  button.disabled = DEMO;
  if (DEMO) button.textContent = t("hardware_test.no_device");
}

/** Shows the start button. The device keeps its own screen until the user presses it. */
export function showTests() {
  $("hardware-test").hidden = false;
  draw();
}

/** For a button somewhere else, after showTests() */
export const startTest = (tab: Tab) => start(tab);

/** Also ends a running test, but not the calibration of the battery */
export function hideTests() {
  $("hardware-test").hidden = true;
  stop();
}
