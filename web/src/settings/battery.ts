// How full the battery is. When the level does not seem right, the calibration in the hardware test measures this battery.
import { DEMO } from "../common/demo";
import { $, find, h, type Children } from "../common/dom";
import { t } from "../common/i18n";
import { startTest } from "../hardware-test";
import { admin, store } from "./store";

function openTest() {
  store.view = { tab: "system", system: "test" };
  admin.render();
  startTest("battery");
}

export function batterySettings(): Children[] {
  const now = h("p", { id: "battery-now", role: "status" });
  // A sensor for the level needs no calibration
  if (!store.device.use_adc_battery_calculator) return [now];
  return [now, h("h3", {}, t("system.battery.seems_wrong")), h("p.muted.small", { id: "battery-calibration" }),
    h("button", { onclick: openTest, disabled: DEMO }, t("system.battery.open_test"))];
}

/** Follows the device */
export function drawBattery() {
  if (!find("battery-now")) return;
  const { battery_state: state, battery_mv: mv, battery_percent: percent, battery_calibrated, battery_calibrating } = store.device;
  $("battery-now").textContent = mv !== undefined ? t("system.battery.now", { volts: (mv / 1000).toFixed(2), percent })
    : percent !== undefined ? t("system.battery.now_level", { percent })
    : state === "usb" ? t("system.battery.on_usb") : state === "implausible" ? t("common.implausible") : t("common.measuring");
  const calibration = find("battery-calibration");
  if (calibration) calibration.textContent = t(battery_calibrating ? "system.battery.calibrating" : battery_calibrated ? "system.battery.calibrated" : "system.battery.not_calibrated");
}
