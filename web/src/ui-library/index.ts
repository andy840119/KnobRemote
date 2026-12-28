// Shows parts of the UI library on the device, with values from here. The device decides what is shown, so every open
// page and the device agree. Only the style is a setting, which the device keeps. It is the start of a theme: everything
// in it is sent as `theme`.
import icons from "../../../components/knob_remote/icons.json";
import { $, choices, h, saveFile, svg } from "../common/dom";
import { type Command, type Library, type Operation, readLibrary, sendLibrary, type Theme } from "./api";
import {
  BUTTONS, currentExample, describe, EXAMPLES, type Kind, kindOf, KINDS, MIDDLE_COLORS, MIDDLES, OVERLAY_LINES, PANEL_LINES, partNames, RINGS, UX, UX_HOW,
} from "./examples";
import { forgetScreen, updateScreen } from "./screen";
import "./style.css";
import { readTheme, writeTheme } from "./theme-file";

const POLL_MS = 300;
const OPERATIONS: Partial<Record<Operation, string>> = {
  turn_left: "往左轉", turn_right: "往右轉", tap_middle: "點中間", tap_button: "點按鈕", enter: "播放進場", leave: "播放退場",
};

let library: Library | null = null;
let run = 0;  // the poll that counts: opening the part again starts a new one
let sending = 0;
let beforeImport: Theme | null = null;

const isOpen = () => !$("ui-library").hidden;
const message = (text: string) => { $("library-message").textContent = text; };

/** Tells whether the device got it */
async function send(command: Command) {
  let ok = true;
  sending++;
  try {
    await sendLibrary(command);
    library = await readLibrary();
    message("");
  } catch {
    message("裝置沒有收到，請再試一次");
    ok = false;
  }
  sending--;
  draw();
  return ok;
}

/** `before` is the style from before an import, which can be brought back */
async function sendTheme(theme: Partial<Theme>, done = "已儲存到裝置", before: Theme | null = null) {
  const ok = await send({ theme });
  if (ok) beforeImport = before;
  themeMessage(ok ? done : "沒有儲存，請再試一次", !ok);
}
function themeMessage(text: string, isError = false) {
  $("theme-message").textContent = text;
  $("theme-message").classList.toggle("bad", isError);
  $("theme-undo").hidden = !beforeImport;
}
async function importTheme(input: HTMLInputElement) {
  const file = input.files?.[0];
  if (!file || !library) return;
  const before = library.theme, theme = readTheme(await file.text());
  input.value = "";  // so that the same file can be chosen again
  if (typeof theme === "string") themeMessage(`沒有匯入：${theme}`, true);
  else sendTheme(theme, "已匯入，並儲存到裝置", before);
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
  try {
    const answer = await readLibrary();
    if (id !== run) return;
    if (!sending) library = answer;
    if (!answer.active) await sendLibrary({ active: true });  // the device was started again
    message("");
  } catch {
    message("連不上裝置，正在重試");
  }
  draw();
  setTimeout(() => poll(id), POLL_MS);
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
      h("option", { value: CUSTOM, disabled: true, hidden: true }, "自訂"));
  }
  setInput("library-example", key);
}
/** Each kind comes back with what it showed last */
const lastValues: Record<Kind, Command> = { overlay: { panel: "none" }, panel: { panel: "few" } };

function draw() {
  if (!library) return;
  const now = library, isPanel = now.panel !== "none", example = currentExample(now);
  const kind = kindOf(now);
  if (isPanel) lastValues.panel = { panel: now.panel };
  choices("library-list", KINDS, kind, (next) => { if (next !== kind) send(lastValues[next]); });
  drawExamples(kind, example?.[0]);
  $("library-parts").textContent = partNames(now).join("、");
  $("library-try").textContent = [isPanel && UX_HOW[now.ux], example?.[1].try ?? "自己選的組合。"].filter(Boolean).join("");
  choices("library-ux", UX, now.ux, (ux) => send({ ux }));
  $("library-canvas").hidden = !now.screen;
  $("library-screen-note").hidden = !now.screen;
  if (now.active && $<HTMLInputElement>("library-live").checked) updateScreen($("library-canvas"), now.screen);

  for (const part of document.querySelectorAll<HTMLElement>("[data-overlay-only]")) part.hidden = isPanel;
  for (const part of document.querySelectorAll<HTMLElement>("[data-panel-only]")) part.hidden = !isPanel;
  if (!brightness.sending) {
    setInput("library-brightness", String(now.brightness));
    $("library-brightness-value").textContent = `${now.brightness}%`;
  }
  setInput("library-ring", now.ring);
  setInput("library-middle", now.middle);
  setInput("library-button", now.button);
  $<HTMLInputElement>("library-check").checked = now.check;
  $<HTMLInputElement>("library-no-hue").checked = now.hue < 0;
  if (now.hue >= 0) setInput("library-hue", String(now.hue));
  $("library-hue-value").textContent = now.hue < 0 ? "沒有顏色" : `${now.hue}°`;
  setInput("library-level", String(now.level));
  $("library-level-value").textContent = `${now.level}%`;
  setInput("library-text", now.text);
  for (const button of $("library-icons").querySelectorAll<HTMLElement>("[data-key]"))
    button.setAttribute("aria-pressed", String(button.dataset.key === now.icon));

  choices("theme-overlay", OVERLAY_LINES, now.theme.overlay_lines, (overlay_lines) => sendTheme({ overlay_lines }));
  choices("theme-middle", MIDDLE_COLORS, now.theme.middle, (middle) => sendTheme({ middle }));
  choices("theme-panel", PANEL_LINES, now.theme.panel_lines, (panel_lines) => sendTheme({ panel_lines }));

  const log = $("library-log"), atEnd = log.scrollHeight - log.scrollTop - log.clientHeight < 40;
  log.textContent = now.events.map(describe).join("\n") || "轉動旋鈕或點螢幕，這裡會出現元件收到的操作。";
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
    h("div.card", { id: "library-list", "aria-label": "UI 的種類" }),
    h("section.card", {},
      h("canvas", { id: "library-canvas", width: 360, height: 360, role: "img", "aria-label": "裝置的畫面" }),
      h("p.bad.small", { id: "library-message", role: "status" }),
      h("p", { id: "library-try" }),
      h("h3", {}, h("label", { htmlFor: "library-brightness" }, "裝置的螢幕亮度"), " ", h("span", { id: "library-brightness-value" })),
      h("input", { type: "range", id: "library-brightness", min: "1", max: "100", oninput: (event: Event) => sendBrightness(Number((event.target as HTMLInputElement).value)) }),
      h("p.muted.small", {}, "只在這個頁面使用，切回硬體測試會恢復。上面的畫面不會跟著變暗。"),
      h("p.muted.small", {}, "可以直接操作裝置，或用這些按鈕："),
      h("div.actions", { id: "library-operations" }, (Object.entries(OPERATIONS) as [Operation, string][]).map(([key, name]) =>
        h("button", { "data-key": key, "data-overlay-only": key === "enter" || key === "leave", onclick: () => send({ do: key }) }, name))),
      h("div", { id: "library-screen-note" },
        checkbox("library-live", "在這裡顯示裝置的畫面", { checked: true, onchange: () => { forgetScreen(); draw(); } }),
        h("p.muted.small", {}, "畫面每秒約更新 2 次。評估動畫順不順時請看裝置，並先取消勾選，因為傳送畫面會佔用裝置。")),
      h("h3", {}, "收到的操作"),
      h("pre", { id: "library-log", tabindex: "0" })),
    h("div", { id: "library-side" },
      h("section.card", { id: "library-settings" },
        h("h2", {}, "樣式設定"),
        h("p.muted.small", {}, "會改變裝置上所有的 UI。選了就存在裝置裡，重新啟動後也會保留。"),
        h("h3", {}, "全螢幕 UI：外圈和中間的分隔"), h("div.actions", { id: "theme-overlay" }),
        h("h3", {}, "全螢幕 UI：中間的底色"), h("div.actions", { id: "theme-middle" }),
        h("h3", {}, "Panel：區塊的分隔"), h("div.actions", { id: "theme-panel" }),
        h("div.actions", { id: "theme-files" },
          h("button", { id: "theme-export", onclick: () => { if (library) saveFile("knobremote-theme.json", writeTheme(library.theme), "application/json"); } }, "匯出"),
          h("button", { id: "theme-import", onclick: () => $("theme-file").click() }, "匯入"),
          h("button", { id: "theme-undo", hidden: true, onclick: () => { if (beforeImport) sendTheme(beforeImport, "已復原"); } }, "復原匯入"),
          h("input", { type: "file", id: "theme-file", accept: ".json,application/json", hidden: true, "aria-label": "匯入檔案", onchange: (event: Event) => importTheme(event.target as HTMLInputElement) })),
        h("p.small", { id: "theme-message", role: "status" })),
      h("section.card", { id: "library-content" },
        h("h2", {}, "預覽內容"),
        h("p.muted.small", {}, "只用來測試元件，不會儲存，也不會改變任何設定。"),
        h("label.field", {}, "範例", h("select", { id: "library-example", onchange: (event: Event) => {
          if (library) send(EXAMPLES[kindOf(library)][(event.target as HTMLSelectElement).value].values);
        } })),
        h("p.muted.small", {}, "使用的元件：", h("span", { id: "library-parts" })),
        h("div", { "data-overlay-only": true },
          select("library-ring", "外圈", RINGS, (ring) => send({ ring } as Command)),
          select("library-middle", "中間", MIDDLES, (middle) => send({ middle } as Command)),
          select("library-button", "按鈕", BUTTONS, (button) => send({ button } as Command)),
          checkbox("library-check", "需要套用（middle-check）", { onchange: (event: Event) => send({ check: checked(event) }) })),
        h("div", { "data-panel-only": true }, h("h3", {}, "操作方式"), h("div.actions", { id: "library-ux" })),
        range("library-hue", 360, "色相", (hue) => send({ hue })),
        checkbox("library-no-hue", "沒有顏色", { onchange: (event: Event) => send({ hue: checked(event) ? -1 : Number($<HTMLInputElement>("library-hue").value) }) }),
        h("div", { "data-overlay-only": true },
          range("library-level", 100, "數值", (level) => send({ level })),
          h("h3", {}, h("label", { htmlFor: "library-text" }, "文字")),
          h("input", { type: "text", id: "library-text", maxLength: 20, onchange: (event: Event) => send({ text: (event.target as HTMLInputElement).value }) }),
          h("h3", {}, "圖示"),
          h("div", { id: "library-icons" }, Object.entries(icons).map(([name, { path }]) =>
            h("button", { "data-key": name, title: name, "aria-label": name, onclick: () => send({ icon: name }) },
              svg("svg", { viewBox: "0 0 24 24" }, svg("path", { d: path })))))))));
}

/** Shows the preview on the device */
export async function openLibrary() {
  if (!$("ui-library").childElementCount) build();
  $("ui-library").hidden = false;
  forgetScreen();
  const id = ++run;
  await send({ active: true });
  poll(id);
}
/** The device goes back to its tests */
export function closeLibrary() {
  if (!isOpen()) return;
  run++;
  $("ui-library").hidden = true;
  sendLibrary({ active: false }).catch(() => {});  // the tests show that the device cannot be reached
}
export const isLibraryActive = () => readLibrary().then((answer) => answer.active, () => false);
