import { t } from "../../common/i18n";
import type { Battery } from "../api";
import { $, tableRow } from "../../common/dom";
import { arc, bigText, BLUE, C, text, track, WHITE } from "../../common/drawing";
import type { Test } from "./test";

const SUPPLIES: Record<Battery["state"], string> = { unknown: t("量測中"), battery: t("電池"), usb: "USB", implausible: t("讀數異常") };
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
  name: t("電池"),
  picture({ battery: b }) {
    if (!b) return [];
    const { state, mv, percent = 0 } = b;
    const supply = { ...SUPPLIES, battery: t`約 ${percent}%`, usb: t("USB 供電") }[state];
    return [track(), percent > 0 && arc(0, percent * 3.59, 178, 32, BLUE), mv !== undefined && bigText((mv / 1000).toFixed(2)), text(C, 236, 24, WHITE, supply)];
  },
  setup() {
    $("battery-reset").onclick = forget;
  },
  started: forget,
  update: (s) => watchBattery(s.battery),
  draw({ battery: b }) {
    if (!b) return;
    $("battery").replaceChildren(...[[t("目前的電源"), SUPPLIES[b.state]], [t("電壓"), volts(b.mv)], [t("最低"), volts(range.min)], [t("最高"), volts(range.max)],
      [t("估計電量"), b.percent === undefined ? "–" : t`約 ${b.percent}%`]].map(tableRow));
  },
};
