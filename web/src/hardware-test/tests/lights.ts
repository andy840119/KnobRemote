import { t } from "../../common/i18n";
import type { LightMode } from "../api";
import { choices, svg } from "../../common/dom";
import { bigText, middleText, polar, TRACK } from "../../common/drawing";
import { send } from "../page";
import type { Test } from "./test";

const MODES: Record<LightMode, string> = { red: t("hardware_test.colors.red"), green: t("hardware_test.colors.green"), blue: t("hardware_test.colors.blue"), white: t("hardware_test.colors.white"), one_by_one: t("hardware_test.lights.one_by_one"), off: t("common.off") };
const COLORS: Record<LightMode, string> = { red: "#f00", green: "#0f0", blue: "#00f", white: "#fff", one_by_one: "#fff", off: TRACK };

export const lights: Test = {
  name: t("common.light_ring"),
  picture({ lights: l }) {
    if (!l) return [];
    const one = l.mode === "one_by_one";
    const dots = [...Array(l.count).keys()].map((i) => {
      const [cx, cy] = polar((i * 360) / l.count, 158);
      return svg("circle", { cx, cy, r: 15, fill: !one || i === l.current - 1 ? COLORS[l.mode] : TRACK });
    });
    return [...dots, one ? bigText(String(l.current)) : middleText(MODES[l.mode])];
  },
  draw: (s) => choices("light-modes", MODES, s.lights?.mode, (mode) => send(`lights ${mode}`)),
};
