// Settings of the app "timer": how much time one step of the knob adds. The rules are in time_steps.h.
import { h } from "../common/dom";
import { t } from "../common/i18n";
import { ERRORS, stepsError } from "./checks";
import { changed, field, numberField, selectField } from "./fields";
import { MAX_STEPS, MAX_TIMER_SECONDS, usualSteps, type TimerStep } from "./model";
import { admin, store } from "./store";

const FIRST = 300;  // seconds, where the device starts
const UNITS: [string, string][] = [["1", t("common.seconds")], ["60", t("system.timer.unit_minutes")], ["3600", t("system.timer.unit_hours")]];
const unitOf = (seconds: number) => (seconds && seconds % 1800 === 0 && seconds >= 3600 ? 3600 : seconds && seconds % 30 === 0 && seconds >= 60 ? 60 : 1);
export function duration(seconds: number) {
  const unit = unitOf(seconds), value = seconds / unit;
  return unit === 3600 ? t("common.duration_hours", { count: value }) : unit === 60 ? t("common.duration_minutes", { count: value }) : t("common.duration_seconds", { count: value });
}

let selected = 0;
const parts = () => store.config.timer.steps;
const startOf = (i: number) => (i > 0 ? parts()[i - 1]!.until : 0);

/** The number and its unit. Another unit keeps the number. */
function durationField(label: string, part: TimerStep, key: "until" | "step") {
  let unit = unitOf(part[key]);
  const value = { get number() { return part[key] / unit; }, set number(number) { part[key] = Math.round(number * unit); } };
  const input = numberField(label, value, "number", { min: 0 }), units = selectField(label, String(unit), UNITS, (next) => {
    const { number } = value;
    unit = Number(next);
    value.number = number;
    changed();
  }).querySelector("select")!;
  units.setAttribute("aria-label", t("system.timer.unit_of", { name: label }));
  return field(label, h("span.duration", {}, input.querySelector("input"), units));
}

/** As TimeSteps::next() */
function next(seconds: number) {
  let from = 0;
  for (const { until, step } of parts()) {
    if (seconds < until) return Math.min(from + (Math.floor((seconds - from) / step) + 1) * step, until);
    from = until;
  }
  return seconds;
}

function example() {
  const last = parts().at(-1)!.until, goal = Math.min(3600, last);
  let seconds = FIRST, turns = 0;
  for (; seconds < goal && turns < 1000; turns++) seconds = next(seconds);
  return last <= FIRST ? t("system.timer.longest", { time: duration(last) }) : t("system.timer.example", { from: duration(FIRST), count: turns, to: duration(seconds), longest: duration(last) });
}

function split() {
  const from = startOf(selected), part = parts()[selected]!;
  const half = from + Math.ceil((part.until - from) / part.step / 2) * part.step;
  parts().splice(selected, 0, { until: half, step: part.step });
}

export function timerSettings() {
  return [h("p.muted.small", {}, t("system.timer.description")),
    h("div.steps", { id: "timer-steps" }), h("p.muted.small", { id: "timer-example" }), h("div", { id: "timer-part" }, editor())];
}

function editor() {
  selected = Math.min(selected, parts().length - 1);
  const part = parts()[selected]!, from = startOf(selected), full = parts().length >= MAX_STEPS;
  const act = (run: () => void) => () => { run(); store.deviceErrors = []; admin.render(); };
  return h("div.part-editor", {}, h("h3", {}, t("system.timer.part_from", { from: duration(from) })),
    durationField(t("system.timer.until"), part, "until"), durationField(t("system.timer.step"), part, "step"),
    h("div.actions-left", {},
      h("button", { disabled: full || part.until - from < part.step * 2, onclick: act(split) }, t("system.timer.split")),
      h("button.danger", { disabled: parts().length < 2, onclick: act(() => { parts().splice(selected, 1); }) }, t("system.timer.delete_part")),
      h("button", { disabled: full || parts().at(-1)!.until >= MAX_TIMER_SECONDS, onclick: act(() => {
        const last = parts().at(-1)!;
        parts().push({ until: Math.min(last.until + last.step, MAX_TIMER_SECONDS), step: Math.min(last.step, MAX_TIMER_SECONDS - last.until) });
        selected = parts().length - 1;
      }) }, t("system.timer.add_part")),
      h("button", { onclick: act(() => { store.config.timer.steps = usualSteps(); selected = 0; }) }, t("common.use_defaults"))));
}

/** Follows the fields */
export function drawSteps(bar: HTMLElement) {
  const bad = stepsError();
  bar.replaceChildren(...parts().map((part, i) => h("button.step" + (i === selected ? ".selected" : "") + (bad?.index === i ? ".bad-step" : ""),
    { "aria-pressed": String(i === selected), "aria-label": t("system.timer.part", { from: duration(startOf(i)), to: duration(part.until), step: duration(part.step) }),
      onclick: () => { selected = i; admin.render(); document.querySelectorAll<HTMLElement>("#timer-steps .step")[i]?.focus(); } },
    h("b", {}, duration(part.step)), h("span.until", {}, duration(part.until)))));
  const note = document.getElementById("timer-example")!;
  note.className = bad ? "message error" : "muted small";
  note.textContent = bad ? ERRORS[bad.code]! : example();
}
export const selectStep = (i: number) => { selected = i; };
