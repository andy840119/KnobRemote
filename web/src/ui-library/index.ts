// Shows parts of the UI library on the device, with values from here. The device decides what is shown, so every open
// page and the device agree. Nothing here is a setting.
import { t } from "../common/i18n";
import icons from "../../../components/knob_remote/icons.json";
import { $, choices, h, svg } from "../common/dom";
import { isMeasuring, onMeasuring, pausedNote } from "../debug";
import { type Command, type Library, type Operation, readLibrary, sendLibrary } from "./api";
import {
  BUTTONS, currentExample, describe, EXAMPLES, isPanel, type Kind, kindOf, KINDS, MIDDLES, partNames, RINGS, UX, UX_HOW,
} from "./examples";
import { forgetScreen, updateScreen } from "./screen";
import "./style.css";

const POLL_MS = 300;
const MEASURING_POLL_MS = 1000;  // disturbs the device less
const OPERATIONS: Partial<Record<Operation, string>> = {
  turn_left: t("ui_library.operations.turn_left"), turn_right: t("ui_library.operations.turn_right"), tap_middle: t("ui_library.operations.tap_middle"), tap_button: t("ui_library.operations.tap_button"), swipe_left: t("ui_library.operations.swipe_left"), swipe_right: t("ui_library.operations.swipe_right"), swipe_up: t("ui_library.operations.swipe_up"),
  swipe_down: t("ui_library.operations.swipe_down"), enter: t("ui_library.operations.play_enter"), leave: t("ui_library.operations.play_leave"),
};

/** The views where an operation does something. "panel" stands for all of them. */
const OPERATED_IN: Partial<Record<Operation, string>> = {
  tap_button: "overlay panel", swipe_left: "panel weather home shade", swipe_right: "panel weather home shade", swipe_up: "shade", swipe_down: "home",
  enter: "overlay", leave: "overlay card card_text weather",
};

let library: Library | null = null;
let run = 0;  // the poll that counts: opening the part again starts a new one
let sending = 0, commands = 0;

const isOpen = () => !$("ui-library").hidden;
const message = (text: string) => { $("library-message").textContent = text; };

async function send(command: Command) {
  sending++;
  commands++;
  try {
    await sendLibrary(command);
    library = await readLibrary();
    message("");
  } catch {
    message(t("common.not_received"));
  }
  sending--;
  draw();
}

/** Sends while the slider moves, but only the newest value when the device is slower */
const brightness = { wanted: 0, sending: false };
async function sendBrightness(value: number) {
  brightness.wanted = value;
  $("library-brightness-value").textContent = `${value}%`;
  if (brightness.sending) return;  // the loop below also sends this one
  brightness.sending = true;
  for (let sent = 0; sent !== brightness.wanted;) {
    sent = brightness.wanted;
    await send({ brightness: sent });
  }
  brightness.sending = false;
}

async function poll(id: number) {
  if (id !== run || !isOpen()) return;
  const before = commands;
  try {
    const answer = await readLibrary();
    if (id !== run) return;
    if (before === commands) library = answer;  // else it can be from before the command
    if (!answer.active) await sendLibrary({ active: true });  // the device was started again
    message("");
  } catch {
    message(t("common.reconnecting"));
  }
  if (!sending) draw();  // not over what the person has just chosen
  setTimeout(() => poll(id), isMeasuring() ? MEASURING_POLL_MS : POLL_MS);
}

/** Not while the person types or moves a slider */
function setInput(id: string, value: string) {
  const input = $<HTMLInputElement | HTMLSelectElement>(id);
  if ((input instanceof HTMLSelectElement || document.activeElement !== input) && input.value !== value) input.value = value;
}

const CUSTOM = "custom";  // parts that are not one of the examples
function drawExamples(kind: Kind, key = CUSTOM) {
  const list = $<HTMLSelectElement>("library-example");
  if (list.dataset.shown !== kind) {
    list.dataset.shown = kind;
    list.replaceChildren(...Object.entries(EXAMPLES[kind]).map(([value, { name }]) => h("option", { value }, name)),
      h("option", { value: CUSTOM, disabled: true, hidden: true }, t("ui_library.custom")));
  }
  setInput("library-example", key);
}
/** Each kind comes back with what it showed last */
const lastValues: Record<Kind, Command> = { overlay: { view: "overlay" }, panel: { view: "few" }, home: { view: "home" } };

function draw() {
  if (!library) return;
  const now = library, example = currentExample(now), kind = kindOf(now), panel = isPanel(now);
  if (kind !== "overlay") lastValues[kind] = { view: now.view };
  choices("library-list", KINDS, kind, (next) => { if (library && next !== kindOf(library)) send(lastValues[next]); });
  drawExamples(kind, example?.[0]);
  $("library-parts").textContent = partNames(now).join(t("common.list_separator"));
  $("library-try").textContent = [panel && UX_HOW[now.ux], example?.[1].try ?? t("ui_library.custom_description")].filter(Boolean).join("");
  choices("library-ux", UX, now.ux, (ux) => send({ ux }));
  $("library-canvas").hidden = !now.screen;
  $("library-screen-note").hidden = !now.screen;
  // Sending the picture takes time from the device, which would change what it measures
  const paused = isMeasuring();
  $<HTMLInputElement>("library-live").disabled = paused;
  $("library-canvas").classList.toggle("paused", paused);
  if (now.active && !paused && $<HTMLInputElement>("library-live").checked) updateScreen($("library-canvas"), now.screen);

  for (const part of document.querySelectorAll<HTMLElement>("[data-views]"))
    part.hidden = !part.dataset.views!.split(" ").includes(panel ? "panel" : now.view);
  if (!brightness.sending) {
    setInput("library-brightness", String(now.brightness));
    $("library-brightness-value").textContent = `${now.brightness}%`;
  }
  setInput("library-ring", now.ring);
  setInput("library-middle", now.middle);
  setInput("library-button", now.button);
  $<HTMLInputElement>("library-check").checked = now.check;
  $<HTMLInputElement>("library-charging").checked = now.on;
  $<HTMLInputElement>("library-no-hue").checked = now.hue < 0;
  if (now.hue >= 0) setInput("library-hue", String(now.hue));
  $("library-hue-value").textContent = now.hue < 0 ? t("ui_library.no_color") : `${now.hue}°`;
  setInput("library-level", String(now.level));
  $("library-level-value").textContent = `${now.level}%`;
  setInput("library-text", now.text);
  for (const button of $("library-icons").querySelectorAll<HTMLElement>("[data-key]"))
    button.setAttribute("aria-pressed", String(button.dataset.key === now.icon));

  const log = $("library-log"), atEnd = log.scrollHeight - log.scrollTop - log.clientHeight < 40;
  log.textContent = now.events.map(describe).join("\n") || t("ui_library.events.empty");
  if (atEnd) log.scrollTop = log.scrollHeight;
}

const select = (id: string, label: string, names: Record<string, string>, change: (key: string) => void) =>
  h("label.field", {}, label, h("select", { id, onchange: (event: Event) => change((event.target as HTMLSelectElement).value) },
    Object.entries(names).map(([value, name]) => h("option", { value }, name))));
const range = (id: string, max: number, label: string, change: (value: number) => void) => [
  h("h3", {}, h("label", { htmlFor: id }, label), " ", h("span", { id: `${id}-value` })),
  h("input", { type: "range", id, min: "0", max: String(max), onchange: (event: Event) => change(Number((event.target as HTMLInputElement).value)) }),
];
const checkbox = (id: string, label: string, props: Record<string, unknown>) =>
  h("label.check", {}, h("input", { type: "checkbox", id, ...props }), label);

function build() {
  const checked = (event: Event) => (event.target as HTMLInputElement).checked;
  $("ui-library").append(
    h("div.card", { id: "library-list", "aria-label": t("ui_library.kinds.title") }),
    h("section.card", {},
      h("div.device-picture", { id: "library-picture" },
        h("canvas", { id: "library-canvas", width: 360, height: 360, role: "img", "aria-label": t("common.device_screen") }),
        pausedNote()),
      h("p.bad.small", { id: "library-message", role: "status" }),
      h("p", { id: "library-try" }),
      h("h3", {}, h("label", { htmlFor: "library-brightness" }, t("ui_library.screen_brightness")), " ", h("span", { id: "library-brightness-value" })),
      h("input", { type: "range", id: "library-brightness", min: "1", max: "100", oninput: (event: Event) => sendBrightness(Number((event.target as HTMLInputElement).value)) }),
      h("p.muted.small", {}, t("ui_library.screen_brightness_description")),
      h("p.muted.small", {}, t("ui_library.operations.description")),
      h("div.actions", { id: "library-operations" }, (Object.entries(OPERATIONS) as [Operation, string][]).map(([key, name]) =>
        h("button", { "data-key": key, "data-views": OPERATED_IN[key], onclick: () => send({ do: key }) }, name))),
      h("div", { id: "library-screen-note" },
        checkbox("library-live", t("ui_library.live.show"), { checked: true, onchange: () => { forgetScreen(); draw(); } }),
        h("p.muted.small", {}, t("ui_library.live.description"))),
      h("h3", {}, t("ui_library.events.title")),
      h("pre", { id: "library-log", tabindex: "0" })),
    h("section.card", { id: "library-content" },
      h("h2", {}, t("ui_library.content")),
      h("p.muted.small", {}, t("ui_library.content_description")),
      h("label.field", {}, t("ui_library.example"), h("select", { id: "library-example", onchange: (event: Event) => {
        if (library) send(EXAMPLES[kindOf(library)][(event.target as HTMLSelectElement).value].values);
      } })),
      h("p.muted.small", {}, t("ui_library.parts"), h("span", { id: "library-parts" })),
      h("div", { "data-views": "overlay" },
        select("library-ring", t("ui_library.ring"), RINGS, (ring) => send({ ring } as Command)),
        select("library-middle", t("ui_library.middle"), MIDDLES, (middle) => send({ middle } as Command)),
        select("library-button", t("ui_library.button"), BUTTONS, (button) => send({ button } as Command)),
        checkbox("library-check", t("ui_library.needs_check"), { onchange: (event: Event) => send({ check: checked(event) }) })),
      h("div", { "data-views": "panel" }, h("h3", {}, t("ui_library.ux.title")), h("div.actions", { id: "library-ux" })),
      h("div", { "data-views": "overlay panel card card_text home" },
        range("library-hue", 360, t("common.hue"), (hue) => send({ hue })),
        checkbox("library-no-hue", t("ui_library.no_color"), { onchange: (event: Event) => send({ hue: checked(event) ? -1 : Number($<HTMLInputElement>("library-hue").value) }) })),
      h("div", { "data-views": "overlay card shade" },
        range("library-level", 100, t("ui_library.value"), (level) => send({ level }))),
      h("div", { "data-views": "shade" },
        h("p.muted.small", {}, t("ui_library.battery_description")),
        checkbox("library-charging", t("ui_library.charging"), { onchange: (event: Event) => send({ on: checked(event) }) })),
      h("div", { "data-views": "overlay card card_text" },
        h("h3", {}, h("label", { htmlFor: "library-text" }, t("ui_library.text"))),
        h("input", { type: "text", id: "library-text", maxLength: 20, onchange: (event: Event) => send({ text: (event.target as HTMLInputElement).value }) }),
        h("h3", {}, t("common.icon")),
        h("div", { id: "library-icons" }, Object.entries(icons).map(([name, { path }]) =>
          h("button", { "data-key": name, title: name, "aria-label": name, onclick: () => send({ icon: name }) },
            svg("svg", { viewBox: "0 0 24 24" }, svg("path", { d: path }))))))));
}

/** Shows the preview on the device */
export async function openLibrary() {
  if (isOpen()) return;
  if (!$("ui-library").childElementCount) {
    build();
    onMeasuring(draw);
    window.addEventListener("pagehide", () => { if (isOpen()) sendLibrary({ active: false }).catch(() => {}); });
  }
  $("ui-library").hidden = false;
  forgetScreen();
  const id = ++run;
  await send({ active: true });
  poll(id);
}
/** The device goes back to its own screen */
export function closeLibrary() {
  if (!isOpen()) return;
  run++;
  $("ui-library").hidden = true;
  sendLibrary({ active: false }).catch(() => {});  // the device also ends by itself a while after the last question
}
export const isLibraryActive = () => readLibrary().then((answer) => answer.active, () => false);
