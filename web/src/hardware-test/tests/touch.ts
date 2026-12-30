import { t } from "../../common/i18n";
import { svg } from "../../common/dom";
import { BLUE } from "../../common/drawing";
import type { Test } from "./test";

export const touch: Test = {
  name: t("hardware_test.touch.title"),
  log: ["touch", "tap", "hold", "hold_release", "swipe", "press_swipe"],
  picture: (s) => [s.touch && svg("circle", { cx: s.touch[0], cy: s.touch[1], r: 20, fill: BLUE })],
};
