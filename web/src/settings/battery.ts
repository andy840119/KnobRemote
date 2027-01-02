// The voltages that count as empty and full. The YAML of the board has them, and the user can replace them. Every battery and every board is a bit different, so the user measures them. The device helps by
// keeping the highest and lowest voltage that it has seen.
import { $, find, h, type Children } from "../common/dom";
import { t } from "../common/i18n";
import { forgetBattery } from "./api";
import { batteryError, ERRORS } from "./checks";
import { changed, numberField, selectField } from "./fields";
import { admin, store } from "./store";

const volts = (mv: number) => (mv / 1000).toFixed(2);
const seen = { battery_empty: () => store.device.battery_lowest_mv, battery_full: () => store.device.battery_highest_mv };
type Key = keyof typeof seen;
/** What is used: what the user has set, or what the YAML has */
function range() {
  const { config: { system }, device } = store;
  return { battery_empty: system.battery_empty ?? device.battery_default_empty_mv ?? 0, battery_full: system.battery_full ?? device.battery_default_full_mv ?? 0 };
}
/** Always both, so that they still fit when the YAML changes */
const set = (key: Key, mv: number) => { Object.assign(store.config.system, range(), { [key]: mv }); };
function draw() {
  store.deviceErrors = [];
  admin.render();
}

function voltage(label: string, key: Key) {
  const value = { get volts() { return range()[key] / 1000; }, set volts(volts) { set(key, Math.round(volts * 1000)); } };
  return [numberField(label, value, "volts", { step: 0.01 }), h("button", { id: `use-${key}`, onclick: () => { set(key, Math.round(seen[key]()! / 10) * 10); draw(); } })];
}

const HOURS = [1, 3, 6, 12, 24];
function deepSleep(): Children[] {
  if (!store.device.can_deep_sleep) return [];
  const { system } = store.config;
  return [h("h3", {}, t("system.battery.deep_sleep")),
    selectField(t("system.battery.deep_sleep_after"), String(system.deep_sleep), [["0", t("common.never")], ...HOURS.map((count): [string, string] => [String(count * 3600), t("common.duration_hours", { count })])],
      (value) => { system.deep_sleep = Number(value); changed(); }),
    h("p.muted.small", {}, t("system.battery.deep_sleep_description"))];
}

export function batterySettings(): Children[] {
  const now = h("p", { id: "battery-now", role: "status" });
  // A sensor for the level needs no voltages
  if (!store.device.use_adc_battery_calculator) return [now, deepSleep()];
  return [now, deepSleep(),
    h("p.muted.small", {}, t("system.battery.description")),
    h("h3", {}, t("system.battery.voltage_full")), voltage(t("common.highest"), "battery_full"),
    h("h3", {}, t("system.battery.voltage_empty")), voltage(t("common.lowest"), "battery_empty"),
    h("p", { id: "battery-error" }), h("div.actions-left", {}, h("button", { id: "battery-defaults", onclick: () => {
      delete store.config.system.battery_empty;
      delete store.config.system.battery_full;
      draw();
    } }, t("common.use_defaults")),
      h("button", { id: "battery-forget", onclick: async () => {
        if (!await forgetBattery()) return;
        delete store.device.battery_lowest_mv;
        delete store.device.battery_highest_mv;
        drawBattery();
      } }, t("system.battery.clear_record"))),
    h("p.muted.small", {}, t("system.battery.accuracy"))];
}

/** Follows the device and the fields */
export function drawBattery() {
  if (!find("battery-now")) return;
  const { battery_state: state, battery_mv: mv, battery_percent: percent } = store.device;
  $("battery-now").textContent = mv !== undefined ? t("system.battery.now", { volts: volts(mv), percent })
    : percent !== undefined ? t("system.battery.now_level", { percent })
    : state === "usb" ? t("system.battery.on_usb") : state === "implausible" ? t("common.implausible") : t("common.measuring");
  if (!find("battery-error")) return;
  for (const key of ["battery_full", "battery_empty"] as const) {
    const mv = seen[key](), button = $<HTMLButtonElement>(`use-${key}`);
    button.disabled = mv === undefined;
    button.textContent = mv === undefined ? t("system.battery.no_record") : key === "battery_full" ? t("system.battery.use_highest", { volts: volts(mv) }) : t("system.battery.use_lowest", { volts: volts(mv) });
  }
  $<HTMLButtonElement>("battery-defaults").disabled = store.config.system.battery_full === undefined;
  $("battery-forget").hidden = seen.battery_full() === undefined;
  const bad = batteryError();
  $("battery-error").className = bad ? "message error" : "";
  $("battery-error").textContent = bad ? ERRORS.battery_invalid! : "";
}
