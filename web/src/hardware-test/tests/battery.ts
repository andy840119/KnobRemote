import { t } from "../../common/i18n";
import type { Battery } from "../api";
import { $, tableRow } from "../../common/dom";
import { send } from "../page";
import { drawCurve } from "./battery-curve";
import { arc, bigText, BLUE, C, text, track, WHITE } from "../../common/drawing";
import type { Test } from "./test";

const SUPPLIES: Record<Battery["state"], string> = { unknown: t("common.measuring"), battery: t("common.battery"), usb: "USB", implausible: t("common.implausible") };
const volts = (mv?: number) => mv === undefined ? "–" : `${(mv / 1000).toFixed(2)} V`;
const range: { min?: number; max?: number } = {};
const forget = () => { range.min = range.max = undefined; };

/** Hours and minutes */
function duration(seconds: number) {
  const hours = Math.floor(seconds / 3600), minutes = Math.floor(seconds / 60) % 60;
  return hours ? t("hardware_test.battery.hours_and_minutes", { hours, minutes }) : t("common.duration_minutes", { count: minutes });
}

let shownCurve = "";
function drawCalibration({ calibration: { state, seconds = 0, end_mv }, curve }: Battery) {
  const running = state === "charging" || state === "discharging", time = duration(seconds);
  const unknown = t(curve ? "hardware_test.battery.calibrated" : "hardware_test.battery.not_calibrated", { time: duration(curve?.seconds ?? 0) });
  $("battery-steps").textContent = t("hardware_test.battery.calibration_steps", { volts: volts(end_mv) });
  $("calibration-message").className = running || state === "idle" || state === "done" ? "small" : "message error";
  $("calibration-message").textContent = {
    idle: unknown, charging: t("hardware_test.battery.charging", { time }), discharging: t("hardware_test.battery.discharging", { time, volts: volts(end_mv) }), done: unknown,
    not_full: t("hardware_test.battery.not_full"), usb: t("hardware_test.battery.usb_came_back"), restarted: t("hardware_test.battery.restarted"),
  }[state];
  $("calibration-start").hidden = running;
  $("calibration-cancel").hidden = !running;
  $("calibration-forget").hidden = running || !curve;
  const key = JSON.stringify(curve ?? "");
  if (key === shownCurve) return;
  shownCurve = key;
  $("battery-curve").replaceChildren(...(curve ? drawCurve(curve.mv) : []));
}

function watchBattery(battery?: Battery) {
  if (!battery) forget();
  if (battery?.mv === undefined) return;
  range.min = Math.min(range.min ?? battery.mv, battery.mv);
  range.max = Math.max(range.max ?? battery.mv, battery.mv);
}

export const battery: Test = {
  name: t("common.battery"),
  picture({ battery: b }) {
    if (!b) return [];
    const { state, mv, percent = 0, calibration } = b, seconds = calibration.seconds ?? 0;
    const supply = calibration.state === "charging" ? t("hardware_test.battery.unplug")
      : calibration.state === "discharging" ? t("hardware_test.battery.calibrating", { time: `${Math.floor(seconds / 3600)}:${String(Math.floor(seconds / 60) % 60).padStart(2, "0")}` }) : { ...SUPPLIES, battery: t("hardware_test.battery.about_percent", { percent }), usb: t("hardware_test.battery.usb") }[state];
    return [track(), percent > 0 && arc(0, percent * 3.59, 178, 32, BLUE), mv !== undefined && bigText((mv / 1000).toFixed(2)), text(C, 236, 24, WHITE, supply)];
  },
  setup() {
    $("battery-reset").onclick = forget;
    $("calibration-start").onclick = () => send("battery start");
    $("calibration-cancel").onclick = () => send("battery cancel");
    $("calibration-forget").onclick = () => send("battery forget");
  },
  started: forget,
  update: (s) => watchBattery(s.battery),
  draw({ battery: b }) {
    if (!b) return;
    $("battery").replaceChildren(...[[t("hardware_test.battery.source"), SUPPLIES[b.state]], [t("hardware_test.battery.voltage"), volts(b.mv)], [t("common.lowest"), volts(range.min)], [t("common.highest"), volts(range.max)],
      [t("hardware_test.battery.level"), b.percent === undefined ? "–" : t("hardware_test.battery.about_percent", { percent: b.percent })]].map(tableRow));
    drawCalibration(b);
  },
};
