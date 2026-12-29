// One section for each test, chosen in the list. The device decides which one is shown, so every open page and the device agree.
import { readState, type State, type Tab } from "./api";
import { $, choices, saveFile, svg } from "../common/dom";
import { C, GREY, text } from "../common/drawing";
import { isMeasuring, onMeasuring, pausedNote } from "../debug";
import { addEvent, logText, remark, trimLog } from "./log";
import { page, send } from "./page";
import "./style.css";
import { TESTS } from "./tests";
import { contactReport } from "./tests/knob";

const POLL_MS = 250;
const MEASURING_POLL_MS = 1000;  // disturbs the device less
const tests = Object.values(TESTS);
let seen = 0;  // the number of the newest event
let drawnTab: Tab | undefined;  // on the picture of the device

function receive(state: State) {
  page.state = state;
  page.message = "";
  if (state.events[state.events.length - 1][0] < seen) {
    // The device counts from 1 again
    remark("── 裝置重新啟動 ──");
    seen = 0;
    for (const test of tests) test.restarted?.();
  }
  const news = state.events.filter(([id]) => id > seen);
  if (seen && news.length && news[0][0] > seen + 1) remark("… 有一部分沒有收到 …");
  for (const event of news) {
    addEvent(event);
    seen = event[0];
    for (const test of tests) test.event?.(event);
  }
  trimLog();
  for (const test of tests) test.update?.(state, news.length > 0);
}

async function poll() {
  if ($("hardware-test").hidden) {
    setTimeout(poll, POLL_MS);
    return;
  }
  try {
    receive(await readState());
  } catch {
    page.message = "連不上裝置，正在重試";
  }
  draw();
  setTimeout(poll, isMeasuring() ? MEASURING_POLL_MS : POLL_MS);
}

function drawScreen(s: State | null) {
  return svg("svg", { viewBox: "-6 -6 372 372", class: "screen", role: "img", "aria-label": "裝置的畫面" },
    svg("circle", { cx: C, cy: C, r: 184, fill: "#000", stroke: "#6b737d", "stroke-width": 2 }),
    ...(s ? [...TESTS[s.tab].picture(s), s.tab !== "display" && text(C, 82, 24, GREY, TESTS[s.tab].name)] : []));
}

function drawLog(tab: Tab) {
  const kinds = TESTS[tab].log;
  $("log-area").hidden = !kinds;
  $("log-note").hidden = tab !== "knob";
  if (!kinds) return;
  const log = $("log"), atEnd = log.scrollHeight - log.scrollTop - log.clientHeight < 40;
  log.textContent = logText(kinds) || "還沒有紀錄。";
  if (atEnd) log.scrollTop = log.scrollHeight;
}

function draw() {
  const s = page.state;
  $("test-message").textContent = page.message;
  if (!isMeasuring() || s?.tab !== drawnTab) $("dial").replaceChildren(drawScreen(s));
  drawnTab = s?.tab;
  if (!s) return;
  const names = Object.fromEntries(s.tabs.map((tab) => [tab, TESTS[tab].name])) as Partial<Record<Tab, string>>;
  choices("tabs", names, s.tab, (tab) => send(`show ${tab}`), "tab");
  $("panel").setAttribute("aria-label", TESTS[s.tab].name);
  for (const part of document.querySelectorAll<HTMLElement>("[data-tab]")) part.hidden = part.dataset.tab !== s.tab;
  for (const test of tests) test.draw?.(s);
  drawLog(s.tab);
}

function report() {
  const s = page.state;
  return [s ? `右 ${s.right}，左 ${s.left}` : "", ...contactReport(), logText()].join("\n") + "\n";
}

export function startTests() {
  page.redraw = draw;
  $("dial-area").append(pausedNote());
  onMeasuring(draw);
  for (const test of tests) test.setup?.();
  $("download").onclick = () => saveFile("knobremote-test.txt", new Blob([report()], { type: "text/plain" }));
  poll();
}
