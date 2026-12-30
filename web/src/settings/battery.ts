// The voltages that count as empty and full. Every battery and every board is a bit different, so the user measures them. The device helps by
// keeping the highest and lowest voltage that it has seen.
import { $, find, h, type Children } from "../common/dom";
import { t } from "../common/i18n";
import { forgetBattery } from "./api";
import { batteryError, ERRORS } from "./checks";
import { numberField } from "./fields";
import { EMPTY } from "./model";
import { admin, store } from "./store";

const volts = (mv: number) => (mv / 1000).toFixed(2);
const seen = { battery_empty: () => store.device.battery_lowest_mv, battery_full: () => store.device.battery_highest_mv };
type Key = keyof typeof seen;
function use(values: Partial<Record<Key, number>>) {
  Object.assign(store.config.system, values);
  store.deviceErrors = [];
  admin.render();
}

function voltage(label: string, key: Key) {
  const { system } = store.config;
  const value = { get volts() { return system[key] / 1000; }, set volts(volts) { system[key] = Math.round(volts * 1000); } };
  return [numberField(label, value, "volts", { step: 0.01 }), h("button", { id: `use-${key}`, onclick: () => use({ [key]: Math.round(seen[key]()! / 10) * 10 }) })];
}

export function batterySettings(): Children[] {
  if (!store.device.battery) return [h("p.muted", {}, t("這個裝置沒有啟用電池"))];
  const { battery_empty, battery_full } = EMPTY().system;
  return [h("p", { id: "battery-now", role: "status" }),
    h("p.muted.small", {}, t("裝置會自動記住用電池時量過的最高和最低電壓。充飽後拔掉 USB，用到裝置自己關機，再接上 USB 回來這裡填入。")),
    h("h3", {}, t("100% 的電壓（V）")), voltage(t("最高"), "battery_full"),
    h("h3", {}, t("0% 的電壓（V）")), voltage(t("最低"), "battery_empty"),
    h("p", { id: "battery-error" }), h("div.actions-left", {}, h("button", { onclick: () => use({ battery_empty, battery_full }) }, t("恢復預設")),
      h("button", { id: "battery-forget", onclick: async () => {
        if (!await forgetBattery()) return;
        delete store.device.battery_lowest_mv;
        delete store.device.battery_highest_mv;
        drawBattery();
      } }, t("清除紀錄（換電池時）"))),
    h("p.muted.small", {}, t("電壓大約每 10 秒量一次。中間的電量照鋰電池的放電曲線計算，不是照比例。"))];
}

/** Follows the device and the fields */
export function drawBattery() {
  if (!find("battery-now")) return;
  const { battery_state: state, battery_mv: mv, battery_percent: percent } = store.device;
  $("battery-now").textContent = mv !== undefined ? t`現在 ${volts(mv)} V，裝置顯示 ${percent}%`
    : state === "usb" ? t("現在用 USB 供電，量不到電池。請拔掉 USB。") : state === "implausible" ? t("讀數異常") : t("量測中");
  for (const key of ["battery_full", "battery_empty"] as const) {
    const mv = seen[key](), button = $<HTMLButtonElement>(`use-${key}`);
    button.disabled = mv === undefined;
    button.textContent = mv === undefined ? t("還沒有紀錄") : key === "battery_full" ? t`填入最高紀錄 ${volts(mv)} V` : t`填入最低紀錄 ${volts(mv)} V`;
  }
  $("battery-forget").hidden = seen.battery_full() === undefined;
  const bad = batteryError();
  $("battery-error").className = bad ? "message error" : "";
  $("battery-error").textContent = bad ? ERRORS.battery_invalid! : "";
}
