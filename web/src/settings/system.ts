import { t } from "../common/i18n";
import { DEMO } from "../common/demo";
import { h, saveFile, type Children } from "../common/dom";
import { playSound, restartDevice, sendFirmware } from "./api";
import { batterySettings } from "./battery";
import { ERRORS, validHostName } from "./checks";
import { changed, field, selectField, textField } from "./fields";
import { closeDialog, dialog } from "./lists";
import { EMPTY, type System } from "./model";
import { SOUNDS } from "./sounds";
import { timerSettings } from "./steps";
import { admin, isDirty, store, type SystemItem } from "./store";
import { findTimeZone } from "./time-zone";

const TIMEOUTS: [string, string][] = [["15", t("15 秒後")], ["30", t("30 秒後")], ["60", t("1 分鐘後")], ["300", t("5 分鐘後")], ["0", t("不關閉")]];
const EXPORT = t("匯出備份");

const check = (label: string, key: "vibration" | "night", done = changed) => h("label.check", {}, h("input", { type: "checkbox", checked: store.config.system[key],
  onchange: (e: Event) => { store.config.system[key] = (e.target as HTMLInputElement).checked; done(); } }), label);
const brightness = (label: string, key: "brightness" | "night_brightness") => field(label, h("input", { type: "range", min: 5, max: 100, step: 5, value: store.config.system[key],
  oninput: (e: Event) => { store.config.system[key] = Number((e.target as HTMLInputElement).value); changed(); } }));
const time = (label: string, key: "night_from" | "night_to") => field(label, h("input", { type: "time", required: true, value: store.config.system[key],
  oninput: (e: Event) => { const { value } = e.target as HTMLInputElement; if (value) { store.config.system[key] = value; changed(); } } }));
const cancel = () => h("button", { onclick: closeDialog }, t("取消"));
const message = (title: string, text = "") => dialog(title, text && h("p.muted", {}, text), h("div.actions", {}, h("button", { onclick: closeDialog }, t("關閉"))));

export const saveBackup = () => saveFile("knobremote.json", new Blob([JSON.stringify(store.config, null, 2)], { type: "application/json" }));

/** With what is new since the settings were saved */
export const complete = (config: object & { system?: Partial<System>; theme?: object }) => {
  const empty = EMPTY();
  const { sound, ...system } = (config.system ?? {}) as Partial<System> & { sound?: boolean };  // older settings only had a switch
  if (sound === false) system.volume ??= 0;
  return { ...empty, ...config, system: { ...empty.system, ...system }, theme: { ...empty.theme, ...config.theme } };
};

function zoneField() {
  const s = store.config.system, here = Intl.DateTimeFormat().resolvedOptions().timeZone;
  const zones = [...new Set([s.time_zone?.id, here, ...Intl.supportedValuesOf("timeZone")])].filter((id) => id !== undefined);
  return selectField(t("時區"), s.time_zone?.id ?? "", [["", t("跟隨 Home Assistant")], ...zones.map((id): [string, string] => [id, id.replaceAll("_", " ")])],
    (id) => { s.time_zone = id ? findTimeZone(id) : null; changed(); });
}

function askForFirmware() {
  const bar = h("progress", { max: 1, value: 0, hidden: true }) as HTMLProgressElement, note = h("p.small", { role: "status" });
  const file = h("input", { type: "file", accept: ".bin" }) as HTMLInputElement;
  const send = h("button.primary", { onclick: async () => {
    const [firmware] = file.files!;
    if (!firmware) { note.textContent = t("還沒有選檔案"); return; }
    (send as HTMLButtonElement).disabled = file.disabled = true;
    bar.hidden = false;
    note.textContent = t("正在更新，不要拔掉電源");
    const done = await sendFirmware(firmware, (part) => { bar.value = part; });
    note.textContent = done ? t("更新完成，裝置正在重新啟動。大約 30 秒後重新整理這個網頁。") : t("更新失敗，裝置還是原本的版本。請確認選的是 OTA 格式（.ota.bin）的檔案。");
    (send as HTMLButtonElement).disabled = file.disabled = false;
  } }, t("開始更新"));
  dialog(t("更新韌體"), h("p", {}, t("更新前先匯出備份，萬一設定不見，就能匯入回來。")), h("p.muted.small", {}, t("在 ESPHome 選 Install、Manual download，下載 OTA 格式的檔案。")),
    file, bar, note, h("div.actions", {}, cancel(), h("button", { onclick: saveBackup }, EXPORT), send));
}

function askToRestart() {
  dialog(t("重新啟動裝置？"), isDirty() && h("p.muted", {}, t("還沒套用的修改會留在這個網頁上。")), h("div.actions", {}, cancel(), h("button.primary", { onclick: async () => {
    const done = await restartDevice();
    message(done ? t("裝置正在重新啟動") : t("連不上裝置"));
  } }, t("重新啟動"))));
}

function askToClear() {
  dialog(t("清除所有設定？"), h("p", {}, t("所有設定都會變回預設值。Wi-Fi 不會改變。")),
    h("p.muted.small", {}, t("按下「套用設定」之後，裝置才會清除。")),
    h("div.actions", {}, cancel(), h("button", { onclick: saveBackup }, EXPORT), h("button.danger", { onclick: () => { store.config = EMPTY(); closeDialog(); admin.render(); } }, t("清除"))));
}

function operation() {
  const s = store.config.system, { device } = store;
  return [selectField(t("操作模式"), s.ux, [["normal", t("Normal UX：看著螢幕點選")], ["knob", t("Knob UX：在任意位置操作")]], (v) => { s.ux = v; changed(); }),
    device.vibration && [h("h3", {}, t("回饋")), check(t("震動"), "vibration")]];
}

function sound() {
  if (!store.device.speaker) return [h("p.muted", {}, t("這個裝置沒有啟用喇叭"))];
  const s = store.config.system, note = h("p.small", { role: "status" });
  const shown = h("span", {}), show = () => { shown.textContent = s.volume ? `${s.volume}%` : t("靜音"); };
  show();
  const volume = field(t("音量"), h("div.with-value", {}, h("input", { type: "range", min: 0, max: 100, step: 5, value: s.volume,
    oninput: (e: Event) => { s.volume = Number((e.target as HTMLInputElement).value); show(); changed(); } }), shown));
  return [volume, h("p.muted.small", {}, t("0 是靜音。在裝置的下拉欄也能調整。")),
    h("h3", {}, t("倒數計時")), selectField(t("時間到的音效"), s.timer_sound, SOUNDS, (id) => { s.timer_sound = id; changed(); }),
    h("button", { onclick: async () => { note.textContent = !s.volume ? t("現在是靜音，先調高音量") : await playSound(s.timer_sound, s.volume) ? "" : t("連不上裝置"); } }, t("在裝置上試聽")), note,
    h("p.muted.small", {}, t("試聽用的是這裡選的音量和音效，不用先套用。所有的倒數計時都用這個音效。"))];
}

function screen() {
  const s = store.config.system;
  const { theme } = store.config;
  return [selectField(t("深淺色"), theme.light ? "light" : "dark", [["dark", t("深色")], ["light", t("淺色")]], (value) => { theme.light = value === "light"; changed(); }),
    brightness(s.night ? t("日間亮度") : t("亮度"), "brightness"),
    check(t("夜間使用另一個亮度"), "night", () => admin.render()),
    s.night && [brightness(t("夜間亮度"), "night_brightness"), time(t("夜間開始"), "night_from"), time(t("夜間結束"), "night_to")],
    selectField(t("關閉螢幕"), String(s.screen_timeout), TIMEOUTS, (v) => { s.screen_timeout = Number(v); changed(); }),
    store.device.battery && selectField(t("使用電池時"), String(s.battery_timeout), [["-1", t("跟上面相同")], ...TIMEOUTS], (v) => { s.battery_timeout = Number(v); changed(); })];
}

function nameAndLanguage() {
  const s = store.config.system, badName = h("p.bad.small", { id: "name-error" });
  const showName = () => { badName.textContent = s.name && !validHostName(s.name) ? ERRORS.name_invalid! : ""; };
  showName();
  const name = textField(t("名稱"), s as { name: string }, "name", { placeholder: store.device.name, maxLength: 31 });
  name.addEventListener("input", showName);
  return [h("h3", {}, t("裝置名稱")), name, badName,
    h("p.muted.small", {}, t("後台的網址會多一個「名稱.local」，原本的網址仍然可以用。")),
    h("h3", {}, t("語言與時間")),
    selectField(t("語言"), s.language, [["zh-TW", "繁體中文"], ["zh-CN", "简体中文"], ["en", "English"]], (v) => { s.language = v; changed(); }), zoneField(),
    h("p.muted.small", {}, t("語言同時用在裝置和後台，套用設定後才會改變。"))];
}

function backup() {
  const file: HTMLInputElement = h("input", { type: "file", accept: ".json", hidden: true, onchange: async () => {
    try {
      const next = JSON.parse(await file.files![0].text());
      if (!Array.isArray(next.pages)) throw new Error();
      store.config = complete(next);
      admin.render();
    } catch { message(t("這個檔案不是 KnobRemote 的備份")); }
  } }) as HTMLInputElement;
  return [file, h("p.muted.small", {}, t("包含所有設定，不包含 Wi-Fi 密碼。")),
    h("button", { onclick: saveBackup }, t("匯出")), h("button", { onclick: () => file.click() }, t("匯入"))];
}

function firmware() {
  const { device } = store;
  return [h("h3", {}, t("韌體")), h("p.muted.small", {}, device.built ? t`編譯時間 ${device.built}，ESPHome ${device.esphome}` : t("讀不到目前的版本")),
    device.update ? h("button", { onclick: askForFirmware }, t("更新韌體")) : h("p.muted.small", {}, t("這個裝置要從 ESPHome 更新。")),
    h("h3", {}, t("維護")), h("button", { onclick: askToRestart }, t("重新啟動")), h("button.danger", { onclick: askToClear }, t("清除設定"))];
}

/** The list at the left. Every app with settings of its own gets an entry in the second group. */
const GROUPS: { name: string; items: { id: SystemItem; name: string; content?: () => Children }[] }[] = [
  { name: t("設定"), items: [
    { id: "operation", name: t("操作與回饋"), content: operation },
    { id: "screen", name: t("螢幕"), content: screen },
    { id: "sound", name: t("聲音"), content: sound },
    { id: "battery", name: t("電池"), content: batterySettings },
    { id: "name", name: t("名稱與語言"), content: nameAndLanguage },
    { id: "backup", name: t("備份"), content: backup },
    { id: "firmware", name: t("韌體與維護"), content: firmware }] },
  { name: t("應用程式"), items: [
    { id: "timer", name: t("倒數計時"), content: timerSettings }] },
  // These have their own part of index.html, shown by index.ts
  { name: t("工程測試"), items: [
    { id: "test", name: t("硬體測試") },
    ...(DEMO ? [] : [{ id: "library" as const, name: "UI library" }])] },
];

export function systemView() {
  const chosen = store.view.system ?? "operation", item = GROUPS.flatMap(({ items }) => items).find(({ id }) => id === chosen)!;
  const button = ({ id, name }: (typeof GROUPS)[0]["items"][0]) => h("button", { "aria-current": String(id === chosen), onclick: () => {
    store.view.system = id;
    admin.render();
    document.querySelector<HTMLElement>("#system-list [aria-current=true]")?.focus();
  } }, name);
  return h("div.sections", { className: item.content ? "sections" : "sections only-list" },
    h("div", { id: "system-list" }, GROUPS.map(({ name, items }) => h("div.card", { role: "group", "aria-label": name }, h("h3", {}, name), items.map(button)))),
    item.content && h("section.card", { id: `system-${chosen}` }, h("h2", {}, item.name), item.content()));
}
