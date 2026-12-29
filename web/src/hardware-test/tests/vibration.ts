import type { Brake, Custom, Motor, MotorType, Vibrations } from "../api";
import { $, h, saveFile } from "../../common/dom";
import { page, send } from "../page";
import { EFFECT_GROUPS } from "./effects";
import type { Test } from "./test";
import { drawRecording, record } from "./vibration-recording";
import { CUSTOM, MAX_CUSTOMS, MAX_MS, MAX_NAME, MAX_STEPS, readFile, writeFile } from "./vibration-file";

const MOTOR_TYPES: Record<MotorType, string> = { linear: "線性馬達", rotating: "轉子馬達" };
const BRAKES: Record<Brake, string> = { off: "不煞車", normal: "一般", strong: "強", manual: "反向推（自己設定）" };

/** What the page shows. Every change goes to the device, which saves it. */
let shown: Vibrations = { short: 0, long: 0, customs: [] };
/** Before the last import */
let old: Vibrations | null = null;
/** The custom vibration that is being edited */
let open = -1;

// ---------------- To and from the device ----------------

/** One after the other, because the device takes only one command at a time */
let last: Promise<unknown> = Promise.resolve();
let waiting = 0, sentAt = 0;
function queue(command: string) {
  waiting++;
  last = last.then(() => send(command)).then(() => { waiting--; sentAt = Date.now(); });
}
const save = () => queue(`motor_set ${JSON.stringify(shown)}`);
/** The effect of the last test, which can then be recorded */
let played = CUSTOM;
function play(effect: number) {
  played = effect;
  queue(`motor_play ${effect}`);
}
/** Pushes the other way only work when the chip does not brake by itself */
const canPushBack = (brake: Brake) => brake === "manual" || page.state?.motor?.type === "rotating";
const frequency = ({ result, hz }: Motor) => result === "linear" ? (hz[0] + hz[1]) / 2 : 0;

/** Another page can change them too. The answers right after a change can still have the old values. */
function receive({ short, long, customs }: Motor) {
  const news: Vibrations = { short, long, customs };
  if (waiting || Date.now() - sentAt < 1000 || JSON.stringify(news) === JSON.stringify(shown)) return;
  shown = structuredClone(news);
  drawVibrations();
}

// ---------------- Drawing ----------------

function resultText({ checking, ready, result, hz, type }: Motor) {
  const used = type === result ? "已經套用。" : "目前手動選了另一種。";
  if (checking) return "檢查中，馬達會震動約 4 秒…";
  if (result === "linear") return `量到 ${hz.join(" Hz 和 ")} Hz，兩次相近，所以是線性馬達。${used}`;
  if (result === "rotating") return `沒有固定的共振頻率，應該是轉子馬達。${used}`;
  if (result === "unknown") return "無法判斷，設定沒有改變。請確認裝置有震動，再檢查一次。";
  if (result === "no_answer" || !ready) return "震動晶片沒有回應";
  return "還沒檢查。檢查會量馬達的共振頻率，並校正震動晶片。";
}

const options = (names: Record<string, string>) => Object.entries(names).map(([value, text]) => h("option", { value }, text));
const nameOf = (i: number) => shown.customs[i].name || `自訂 ${i + 1}`;
const effectName = (effect: number) => effect >= CUSTOM ? shown.customs[effect - CUSTOM] && nameOf(effect - CUSTOM)
  : Object.values(EFFECT_GROUPS).map((effects) => effects[effect]).find(Boolean);

/** The two lists of effects, with the custom ones first */
function drawChoices() {
  for (const key of ["short", "long"] as const) {
    const list = $<HTMLSelectElement>(`motor-${key}`);
    list.replaceChildren(
      ...(shown.customs.length ? [h("optgroup", { label: "自訂" }, shown.customs.map((_, i) => h("option", { value: CUSTOM + i }, nameOf(i))))] : []),
      ...Object.entries(EFFECT_GROUPS).map(([label, effects]) =>
        h("optgroup", { label }, Object.entries(effects).map(([id, name]) => h("option", { value: id }, `${id}　${name}`)))));
    list.value = String(shown[key]);
  }
}

function stepView(i: number, j: number) {
  const { steps } = shown.customs[i], step = steps[j];
  const strength = h("span", {}, `${step[0]}%`);
  return h("div.step", { role: "group", "aria-label": `第 ${j + 1} 段` },
    h("span.muted.small", {}, `第 ${j + 1} 段`),
    h("label", {}, "力道 ", h("input", { type: "range", min: canPushBack(shown.customs[i].brake) ? -100 : 0, max: 100, step: 5, value: step[0],
      oninput: (e: Event) => { strength.textContent = `${(e.target as HTMLInputElement).value}%`; },
      onchange: (e: Event) => { step[0] = (e.target as HTMLInputElement).valueAsNumber; save(); } }), strength),
    h("label", {}, "時間 ", h("input", { type: "number", min: 1, max: MAX_MS, value: step[1], onchange: (e: Event) => {
      const input = e.target as HTMLInputElement;
      step[1] = Math.min(MAX_MS, Math.max(1, Math.round(input.valueAsNumber) || 1));
      input.value = String(step[1]);
      save();
    } }), " ms"),
    h("button", { disabled: steps.length === 1, "aria-label": `移除第 ${j + 1} 段`, onclick: () => { steps.splice(j, 1); save(); drawCustoms(); } }, "移除"));
}

function editor(i: number) {
  const custom = shown.customs[i];
  const isUsed = [shown.short, shown.long].includes(CUSTOM + i);
  const brake = h("select", { onchange: (e: Event) => { changeBrake(i, (e.target as HTMLSelectElement).value as Brake); } }, options(BRAKES)) as HTMLSelectElement;
  brake.value = custom.brake;
  brake.querySelector<HTMLOptionElement>("[value=manual]")!.disabled = !page.state?.motor?.can_push_back;
  return h("div.editor", {},
    h("label.field", {}, "名稱", h("input", { type: "text", maxLength: MAX_NAME, value: custom.name, placeholder: `自訂 ${i + 1}`, onchange: (e: Event) => {
      custom.name = (e.target as HTMLInputElement).value.trim();
      $(`custom-name-${i}`).textContent = nameOf(i);
      save();
      drawChoices();
    } })),
    custom.steps.map((_, j) => stepView(i, j)),
    h("label.field.brake", {}, "煞車", brake),
    h("div.actions", {},
      h("button", { disabled: custom.steps.length >= MAX_STEPS, onclick: () => { custom.steps.push([...custom.steps[custom.steps.length - 1]]); save(); drawCustoms(); } }, "加一段"),
      h("button", { disabled: isUsed, onclick: () => remove(i) }, isUsed ? "使用中，不能刪除" : "刪除這組")));
}

function drawCustoms() {
  $("customs").replaceChildren(...shown.customs.map((_, i) => h("div.custom", { role: "group", "aria-label": `自訂 ${i + 1}` },
    h("div.effect", {}, h("span", { id: `custom-name-${i}` }, nameOf(i)),
      h("button", { "aria-expanded": String(open === i), onclick: () => { open = open === i ? -1 : i; drawCustoms(); } }, open === i ? "收起" : "編輯"),
      h("button", { onclick: () => play(CUSTOM + i) }, "測試")),
    open === i && editor(i))));
  $<HTMLButtonElement>("custom-add").disabled = shown.customs.length >= MAX_CUSTOMS;
  $("custom-add").textContent = open >= 0 ? "複製成新的一組" : "加一組";
}

function drawVibrations() {
  if (open >= shown.customs.length) open = -1;
  drawChoices();
  drawCustoms();
}

function drawMotor(motor: Motor) {
  $("motor-result").textContent = resultText(motor);
  $("motor-calibrated").textContent = motor.calibrated ? "已校正" : "未校正";
  $<HTMLFieldSetElement>("motor-controls").disabled = motor.checking;
  const type = $<HTMLSelectElement>("motor-type");
  if (type.dataset.shown !== motor.type) type.value = type.dataset.shown = motor.type;
  $("customs").classList.toggle("rotating", motor.type === "rotating");
  const hz = frequency(motor);
  $("swing").textContent = hz ? `這顆馬達擺動一次約 ${(1000 / hz).toFixed(1)} ms。` : "";
  receive(motor);
  drawRecording(motor.recording, hz);
}

// ---------------- Changes ----------------

function changeBrake(i: number, brake: Brake) {
  const custom = shown.customs[i], { steps } = custom;
  custom.brake = brake;
  if (brake === "manual" && steps.length === 1) steps.push([-steps[0][0], Math.max(1, steps[0][1] - 1)]);
  if (!canPushBack(brake)) for (const step of steps) step[0] = Math.max(0, step[0]);
  save();
  drawCustoms();
}

/** One swing, and almost one back to stop it, or what the chip can do by itself */
function newCustom(): Custom {
  const motor = page.state?.motor, hz = motor && frequency(motor);
  if (!motor?.can_push_back || !hz) return { name: "", brake: "normal", steps: [[100, 10]] };
  const ms = Math.round(1000 / hz);
  return { name: "", brake: "manual", steps: [[100, ms], [-100, Math.max(1, ms - 1)]] };
}

/** A copy of the open one, so that small differences are easy to compare */
function add() {
  const from = shown.customs[open];
  shown.customs.push(from ? { ...structuredClone(from), name: "" } : newCustom());
  open = shown.customs.length - 1;
  save();
  drawVibrations();
}

function remove(i: number) {
  shown.customs.splice(i, 1);
  for (const key of ["short", "long"] as const) if (shown[key] > CUSTOM + i) shown[key]--;
  open = -1;
  save();
  drawVibrations();
}

function replace(vibrations: Vibrations, message: string) {
  shown = vibrations;
  open = -1;
  save();
  drawVibrations();
  $("file-message").textContent = message;
  $("import-undo").hidden = !old;
}

async function importFile(file: File) {
  const motor = page.state?.motor;
  const result = readFile(await file.text());
  if (typeof result === "string") {
    $("file-message").textContent = `沒有匯入：${result}`;
    return;
  }
  old = shown;
  const other = motor && motor.type !== result.motor ? `這個檔案是在${MOTOR_TYPES[result.motor]}上做的，這裡是${MOTOR_TYPES[motor.type]}，手感會不同。` : "";
  replace(result.vibrations, `已匯入 ${result.vibrations.customs.length} 組自訂震動。${other}`);
}

export const vibration: Test = {
  name: "震動",
  picture: () => [],
  setup() {
    $("vibrate-short").onclick = $("motor-short-play").onclick = () => { played = shown.short; queue("vibrate_short"); };
    $("vibrate-long").onclick = $("motor-long-play").onclick = () => { played = shown.long; queue("vibrate_long"); };
    $("motor-check").onclick = () => queue("motor_check");
    const type = $<HTMLSelectElement>("motor-type");
    type.append(...options(MOTOR_TYPES));
    type.onchange = () => queue(`motor_type ${type.value}`);
    for (const key of ["short", "long"] as const) {
      const list = $<HTMLSelectElement>(`motor-${key}`);
      list.onchange = () => { shown[key] = Number(list.value); save(); drawCustoms(); };
    }
    $("custom-add").onclick = add;
    $("record").onclick = () => {
      const name = effectName(played);
      if (!name) return;
      record(name);
      queue(`motor_record ${played}`);
    };
    $("export").onclick = () => { if (page.state?.motor) saveFile("knobremote-vibration.json", new Blob([writeFile(shown, page.state.motor)], { type: "application/json" })); };
    const file = $<HTMLInputElement>("import-file");
    $("import").onclick = () => file.click();
    file.onchange = () => {
      if (file.files?.[0]) importFile(file.files[0]);
      file.value = "";  // so that the same file can be chosen again
    };
    $("import-undo").onclick = () => {
      if (!old) return;
      const before = old;
      old = null;
      replace(before, "已復原");
    };
  },
  draw({ motor }) {
    // Without a chip that KnobRemote drives, there are only the two vibrations
    $("vibrate").hidden = !!motor;
    $("motor").hidden = !motor;
    if (motor) drawMotor(motor);
  },
};
