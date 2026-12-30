import { t } from "../../common/i18n";
import type { Battery } from "../api";
import { $, tableRow } from "../../common/dom";
import { arc, bigText, BLUE, C, text, track, WHITE } from "../../common/drawing";
import type { Test } from "./test";

const SUPPLIES: Record<Battery["state"], string> = { unknown: t("common.measuring"), battery: t("common.battery"), usb: "USB", implausible: t("common.implausible") };
const volts = (mv?: number) => mv === undefined ? "–" : `${(mv / 1000).toFixed(2)} V`;
const range: { min?: number; max?: number } = {};
const forget = () => { range.min = range.max = undefined; };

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
    const { state, mv, percent = 0 } = b;
    const supply = { ...SUPPLIES, battery: t("hardware_test.battery.about_percent", { percent }), usb: t("hardware_test.battery.usb") }[state];
    return [track(), percent > 0 && arc(0, percent * 3.59, 178, 32, BLUE), mv !== undefined && bigText((mv / 1000).toFixed(2)), text(C, 236, 24, WHITE, supply)];
  },
  setup() {
    $("battery-reset").onclick = forget;
  },
  started: forget,
  update: (s) => watchBattery(s.battery),
  draw({ battery: b }) {
    if (!b) return;
    $("battery").replaceChildren(...[[t("hardware_test.battery.source"), SUPPLIES[b.state]], [t("hardware_test.battery.voltage"), volts(b.mv)], [t("common.lowest"), volts(range.min)], [t("common.highest"), volts(range.max)],
      [t("hardware_test.battery.level"), b.percent === undefined ? "–" : t("hardware_test.battery.about_percent", { percent: b.percent })]].map(tableRow));
  },
};
