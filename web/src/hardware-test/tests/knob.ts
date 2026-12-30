import { t } from "../../common/i18n";
import type { DeviceEvent } from "../api";
import { $, choices, tableRow } from "../../common/dom";
import { bigText, leftAndRight, pointer, track } from "../../common/drawing";
import { remark } from "../log";
import { page, send } from "../page";
import type { Test } from "./test";

// The knob closes a switch when it leaves its place, also when it does not reach the next one. Only a whole step
// also touches the other switch, see knob_switch.h. This shows both cases. A contact is everything from the first low line until both were high for QUIET_US.
const QUIET_US = 15000;
const MODES = { turn: t("完整轉一格"), shake: t("只抖動") };
type Mode = keyof typeof MODES;
const MODE_KEYS = Object.keys(MODES) as Mode[];

interface Contact {
  line: number;
  start: number;
  end: number;
  last: number;
  echo: boolean;
  mode: Mode | null;
}

const newResult = () => ({ steps: 0, held: [] as number[], echoes: 0 });
const results = { turn: newResult(), shake: newResult() };
const low = [false, false];
let chosen: Mode | null = null;
let open: Contact | null = null;

function watchContact([, us, kind, detail, value]: DeviceEvent) {
  if (kind === "step" && chosen) results[chosen].steps += Math.abs(value);
  if (kind === "lost") open = null;
  if (kind !== "line") return;
  if (open && !low.includes(true) && ((us - open.last) >>> 0) > QUIET_US) endContact();
  const isLow = detail === "low";
  if (isLow && !open) open = { line: value, start: us, end: us, last: us, echo: false, mode: chosen };
  low[value] = isLow;
  if (!open) return;
  open.last = us;
  if (value === open.line) open.end = us;
  else if (isLow) open.echo = true;
}

function endContact() {
  if (!open || low.includes(true)) return;
  const { mode, start, end, echo } = open, held = ((end - start) >>> 0) / 1000;
  open = null;
  if (!mode || held < 1) return;  // shorter is only a bounce
  results[mode].held.push(held);
  results[mode].echoes += +echo;
}

function forgetContact() {
  open = null;
  low.fill(false);
}

function contactRow(mode: Mode) {
  const { steps, held, echoes } = results[mode];
  const ms = (value: number) => value.toFixed(value < 10 ? 1 : 0);
  return [MODES[mode], t`${steps} 格`, t`${held.length} 次`,
    held.length ? `${ms(Math.min(...held))}–${ms(Math.max(...held))} ms` : "–", held.length ? t`${echoes} 次` : "–"];
}

/** The comparison as lines for the downloaded log */
export const contactReport = () => MODE_KEYS.map((mode) => {
  const [name, steps, closed, time, echoes] = contactRow(mode);
  return t`${name}：算成 ${steps}，接點閉合 ${closed}，閉合時間 ${time}，放開時碰到另一邊 ${echoes}`;
});

function chooseMode(mode: Mode) {
  // Pressing the chosen one again stops
  chosen = chosen === mode ? null : mode;
  if (chosen) results[mode] = newResult();
  remark(chosen ? t`── 開始：${MODES[mode]} ──` : t("── 停止比較 ──"));
  page.redraw();
}

const mod = (value: number, n: number) => (value % n + n) % n;

export const knob: Test = {
  name: t("旋鈕"),
  log: ["reset", "line", "step", "lost"],
  picture: (s) => [track(), pointer(mod(s.position, s.steps_per_turn) * (360 / s.steps_per_turn)),
    bigText(String(s.position)), ...leftAndRight(s.left, s.right)],
  setup() {
    $("reset").onclick = () => send("reset");
  },
  event: watchContact,
  update(_state, hasEvents) {
    if (!hasEvents) endContact();
  },
  started() {
    chosen = null;
    for (const mode of MODE_KEYS) results[mode] = newResult();
    forgetContact();
  },
  restarted: forgetContact,
  draw(s) {
    $("counts").replaceChildren(...[[t("往右的格數"), s.right], [t("往左的格數"), s.left], [t("目前位置"), s.position]].map(tableRow));
    choices("modes", MODES, chosen, chooseMode);
    $("contacts").replaceChildren(...MODE_KEYS.map((mode) => tableRow(contactRow(mode))));
  },
};
