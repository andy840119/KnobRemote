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

const TIMEOUTS: [string, string][] = [["15", t("system.screen.after_15_seconds")], ["30", t("system.screen.after_30_seconds")], ["60", t("system.screen.after_1_minute")], ["300", t("system.screen.after_5_minutes")], ["0", t("system.screen.never_off")]];
const EXPORT = t("system.backup.export_backup");

const check = (label: string, key: "vibration" | "night", done = changed) => h("label.check", {}, h("input", { type: "checkbox", checked: store.config.system[key],
  onchange: (e: Event) => { store.config.system[key] = (e.target as HTMLInputElement).checked; done(); } }), label);
const brightness = (label: string, key: "brightness" | "night_brightness") => field(label, h("input", { type: "range", min: 5, max: 100, step: 5, value: store.config.system[key],
  oninput: (e: Event) => { store.config.system[key] = Number((e.target as HTMLInputElement).value); changed(); } }));
const time = (label: string, key: "night_from" | "night_to") => field(label, h("input", { type: "time", required: true, value: store.config.system[key],
  oninput: (e: Event) => { const { value } = e.target as HTMLInputElement; if (value) { store.config.system[key] = value; changed(); } } }));
const cancel = () => h("button", { onclick: closeDialog }, t("common.cancel"));
const message = (title: string, text = "") => dialog(title, text && h("p.muted", {}, text), h("div.actions", {}, h("button", { onclick: closeDialog }, t("common.off"))));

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
  return selectField(t("system.name.time_zone"), s.time_zone?.id ?? "", [["", t("system.name.follow_home_assistant")], ...zones.map((id): [string, string] => [id, id.replaceAll("_", " ")])],
    (id) => { s.time_zone = id ? findTimeZone(id) : null; changed(); });
}

function askForFirmware() {
  const bar = h("progress", { max: 1, value: 0, hidden: true }) as HTMLProgressElement, note = h("p.small", { role: "status" });
  const file = h("input", { type: "file", accept: ".bin" }) as HTMLInputElement;
  const send = h("button.primary", { onclick: async () => {
    const [firmware] = file.files!;
    if (!firmware) { note.textContent = t("system.firmware.no_file"); return; }
    (send as HTMLButtonElement).disabled = file.disabled = true;
    bar.hidden = false;
    note.textContent = t("system.firmware.updating");
    const done = await sendFirmware(firmware, (part) => { bar.value = part; });
    note.textContent = done ? t("system.firmware.updated") : t("system.firmware.update_failed");
    (send as HTMLButtonElement).disabled = file.disabled = false;
  } }, t("system.firmware.start_update"));
  dialog(t("system.firmware.update"), h("p", {}, t("system.firmware.backup_first")), h("p.muted.small", {}, t("system.firmware.how_to_download")),
    file, bar, note, h("div.actions", {}, cancel(), h("button", { onclick: saveBackup }, EXPORT), send));
}

function askToRestart() {
  dialog(t("system.firmware.confirm_restart"), isDirty() && h("p.muted", {}, t("system.firmware.unapplied_stay")), h("div.actions", {}, cancel(), h("button.primary", { onclick: async () => {
    const done = await restartDevice();
    message(done ? t("system.firmware.restarting") : t("common.disconnected"));
  } }, t("system.firmware.restart"))));
}

function askToClear() {
  dialog(t("system.firmware.confirm_clear"), h("p", {}, t("system.firmware.clear_description")),
    h("p.muted.small", {}, t("system.firmware.clear_after_apply")),
    h("div.actions", {}, cancel(), h("button", { onclick: saveBackup }, EXPORT), h("button.danger", { onclick: () => { store.config = EMPTY(); closeDialog(); admin.render(); } }, t("system.firmware.clear"))));
}

function operation() {
  const s = store.config.system, { device } = store;
  return [selectField(t("system.operation.mode"), s.ux, [["normal", t("system.operation.normal_ux")], ["knob", t("system.operation.knob_ux")]], (v) => { s.ux = v; changed(); }),
    device.vibration && [h("h3", {}, t("system.operation.feedback")), check(t("common.vibration"), "vibration")]];
}

function sound() {
  if (!store.device.speaker) return [h("p.muted", {}, t("system.sound.not_enabled"))];
  const s = store.config.system, note = h("p.small", { role: "status" });
  const shown = h("span", {}), show = () => { shown.textContent = s.volume ? `${s.volume}%` : t("common.muted"); };
  show();
  const volume = field(t("common.volume"), h("div.with-value", {}, h("input", { type: "range", min: 0, max: 100, step: 5, value: s.volume,
    oninput: (e: Event) => { s.volume = Number((e.target as HTMLInputElement).value); show(); changed(); } }), shown));
  return [volume, h("p.muted.small", {}, t("system.sound.volume_description")),
    h("h3", {}, t("common.countdown")), selectField(t("system.sound.timer_sound"), s.timer_sound, SOUNDS, (id) => { s.timer_sound = id; changed(); }),
    h("button", { onclick: async () => { note.textContent = !s.volume ? t("system.sound.is_muted") : await playSound(s.timer_sound, s.volume) ? "" : t("common.disconnected"); } }, t("system.sound.try")), note,
    h("p.muted.small", {}, t("system.sound.try_description"))];
}

function screen() {
  const s = store.config.system;
  const { theme } = store.config;
  return [selectField(t("system.screen.theme"), theme.light ? "light" : "dark", [["dark", t("system.screen.dark")], ["light", t("system.screen.light")]], (value) => { theme.light = value === "light"; changed(); }),
    brightness(s.night ? t("system.screen.day_brightness") : t("common.brightness"), "brightness"),
    check(t("system.screen.use_night_brightness"), "night", () => admin.render()),
    s.night && [brightness(t("system.screen.night_brightness"), "night_brightness"), time(t("system.screen.night_from"), "night_from"), time(t("system.screen.night_to"), "night_to")],
    selectField(t("common.screen_off"), String(s.screen_timeout), TIMEOUTS, (v) => { s.screen_timeout = Number(v); changed(); }),
    store.device.has_battery && selectField(t("system.screen.on_battery"), String(s.battery_timeout), [["-1", t("system.screen.same_as_above")], ...TIMEOUTS], (v) => { s.battery_timeout = Number(v); changed(); })];
}

function nameAndLanguage() {
  const s = store.config.system, badName = h("p.bad.small", { id: "name-error" });
  const showName = () => { badName.textContent = s.name && !validHostName(s.name) ? ERRORS.name_invalid! : ""; };
  showName();
  const name = textField(t("common.name"), s as { name: string }, "name", { placeholder: store.device.name, maxLength: 31 });
  name.addEventListener("input", showName);
  return [h("h3", {}, t("system.name.device_name")), name, badName,
    h("p.muted.small", {}, t("system.name.address_description")),
    h("h3", {}, t("system.name.language_and_time")),
    selectField(t("system.name.language"), s.language, [["zh-TW", "繁體中文"], ["zh-CN", "简体中文"], ["en", "English"]], (v) => { s.language = v; changed(); }), zoneField(),
    h("p.muted.small", {}, t("system.name.language_description"))];
}

function backup() {
  const file: HTMLInputElement = h("input", { type: "file", accept: ".json", hidden: true, onchange: async () => {
    try {
      const next = JSON.parse(await file.files![0].text());
      if (!Array.isArray(next.pages)) throw new Error();
      store.config = complete(next);
      admin.render();
    } catch { message(t("system.backup.not_a_backup")); }
  } }) as HTMLInputElement;
  return [file, h("p.muted.small", {}, t("system.backup.description")),
    h("button", { onclick: saveBackup }, t("system.backup.export")), h("button", { onclick: () => file.click() }, t("system.backup.import"))];
}

function firmware() {
  const { device } = store;
  return [h("h3", {}, t("system.firmware.firmware")), h("p.muted.small", {}, device.built ? t("system.firmware.version", { built: device.built, esphome: device.esphome }) : t("system.firmware.version_unknown")),
    device.update ? h("button", { onclick: askForFirmware }, t("system.firmware.update")) : h("p.muted.small", {}, t("system.firmware.update_from_esphome")),
    h("h3", {}, t("system.firmware.maintenance")), h("button", { onclick: askToRestart }, t("system.firmware.restart")), h("button.danger", { onclick: askToClear }, t("system.firmware.clear_settings"))];
}

/** The list at the left. Every app with settings of its own gets an entry in the second group. */
const GROUPS: { name: string; items: { id: SystemItem; name: string; content?: () => Children; hidden?: () => boolean }[] }[] = [
  { name: t("common.settings"), items: [
    { id: "operation", name: t("system.operation.title"), content: operation },
    { id: "screen", name: t("common.screen"), content: screen },
    { id: "sound", name: t("system.sound.title"), content: sound },
    { id: "battery", name: t("common.battery"), content: batterySettings, hidden: () => !store.device.has_battery },
    { id: "name", name: t("system.name.title"), content: nameAndLanguage },
    { id: "backup", name: t("system.backup.title"), content: backup },
    { id: "firmware", name: t("system.firmware.title"), content: firmware }] },
  { name: t("system.groups.apps"), items: [
    { id: "timer", name: t("common.countdown"), content: timerSettings }] },
  // These have their own part of index.html, shown by index.ts
  { name: t("system.groups.developer_tools"), items: [
    { id: "test", name: t("hardware_test.title") },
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
    h("div", { id: "system-list" }, GROUPS.map(({ name, items }) => h("div.card", { role: "group", "aria-label": name }, h("h3", {}, name), items.filter(({ hidden }) => !hidden?.()).map(button)))),
    item.content && h("section.card", { id: `system-${chosen}` }, h("h2", {}, item.name), item.content()));
}
