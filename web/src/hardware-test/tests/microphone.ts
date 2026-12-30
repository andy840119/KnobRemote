import { t } from "../../common/i18n";
import type { Microphone } from "../api";
import { $, tableRow } from "../../common/dom";
import { arc, bigText, BLUE, leftAndRight, middleText, TRACK } from "../../common/drawing";
import type { Test } from "./test";

type Level = Record<"now" | "min" | "max", number>;
const levels: Record<"left" | "right", Level | null> = { left: null, right: null };
const forget = () => { levels.left = levels.right = null; };

function watchLevels(microphone?: Microphone) {
  if (!microphone) forget();
  if (microphone?.state !== "running") return;
  for (const side of ["left", "right"] as const) {
    const now = microphone[side], old = levels[side] ?? { min: now, max: now };
    levels[side] = { now, min: Math.min(old.min, now), max: Math.max(old.max, now) };
  }
}

const levelRow = (name: string, level: Level | null) =>
  tableRow([name, ...(["now", "min", "max"] as const).map((key) => level ? `${level[key]} dB` : "–")]);

export const microphone: Test = {
  name: t("麥克風"),
  picture({ microphone: m }) {
    if (!m) return [];
    const running = m.state === "running", length = (level: number) => running ? 160 * (1 + level / 90) : 0;
    const left = length(m.left), right = length(m.right);
    return [arc(190, 350, 178, 32, TRACK), arc(10, 170, 178, 32, TRACK),
      left > 1 && arc(190, 190 + left, 178, 32, BLUE), right > 1 && arc(170 - right, 170, 178, 32, BLUE),
      ...(running ? [bigText(String(Math.max(m.left, m.right))), ...leftAndRight(m.left, m.right)]
        : [middleText(m.state === "failed" ? t("沒有訊號") : t("啟動中"))])];
  },
  setup() {
    $("levels-reset").onclick = forget;
  },
  started: forget,
  update: (s) => watchLevels(s.microphone),
  draw(s) {
    $("levels").replaceChildren(levelRow(t("左"), levels.left), levelRow(t("右"), levels.right));
    $("microphone-message").textContent = s.microphone?.state === "failed" ? t("麥克風沒有送來資料，請看裝置的 log。") : "";
  },
};
