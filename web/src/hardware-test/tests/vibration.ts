import type { Motor, MotorType } from "../api";
import { $, h } from "../../common/dom";
import { send } from "../page";
import type { Test } from "./test";

const MOTOR_TYPES: Record<MotorType, string> = { linear: "線性馬達", rotating: "轉子馬達" };
/** Some effects of the DRV2605, by number */
const EFFECTS: Record<number, string> = { 7: "柔和碰撞", 1: "強力點擊", 4: "清脆點擊", 17: "強力點擊 2", 21: "中等點擊", 24: "短促滴答", 26: "輕微滴答", 10: "點兩下", 14: "強力嗡嗡", 47: "嗡嗡", 52: "連續脈動" };

function resultText({ checking, ready, result, hz, type }: Motor) {
  const used = type === result ? "已經套用。" : "目前手動選了另一種。";
  if (checking) return "檢查中，馬達會震動約 4 秒…";
  if (result === "linear") return `量到 ${hz.join(" Hz 和 ")} Hz，兩次相近，所以是線性馬達。${used}`;
  if (result === "rotating") return `沒有固定的共振頻率，應該是轉子馬達。${used}`;
  if (result === "unknown") return "無法判斷，設定沒有改變。請確認裝置有震動，再檢查一次。";
  if (result === "no_answer" || !ready) return "震動晶片沒有回應";
  return "還沒檢查。檢查會量馬達的共振頻率，並校正震動晶片。";
}

function motorView(motor: Motor) {
  /** A list that sends the chosen value at once */
  const list = (name: string, command: string, names: Record<string, string>, chosen: string) =>
    h("label.field", {}, name, h("select", { disabled: motor.checking, onchange: (e: Event) => send(`${command} ${(e.target as HTMLSelectElement).value}`) },
      Object.entries(names).map(([id, text]) => h("option", { value: id, selected: id === chosen }, text))));
  const effect = (key: "short" | "long", name: string) =>
    list(name, `motor_${key}`, { [motor[key]]: `效果 ${motor[key]}`, ...EFFECTS }, String(motor[key]));
  return [h("h2", {}, "馬達"), h("p.small", { role: "status" }, resultText(motor)),
    h("div", {}, h("button", { onclick: () => send("motor_check"), disabled: motor.checking }, "檢查馬達")),
    list("種類", "motor_type", MOTOR_TYPES, motor.type),
    h("p.muted.small", {}, motor.calibrated ? "已校正" : "未校正"),
    effect("short", "短震動"), effect("long", "長震動"),
    h("p.muted.small", {}, "選了就會震動一次，並馬上儲存。")];
}

export const vibration: Test = {
  name: "震動",
  picture: () => [],
  setup() {
    $("vibrate-short").onclick = () => send("vibrate_short");
    $("vibrate-long").onclick = () => send("vibrate_long");
  },
  draw({ motor }) {
    // Only when something changed, or an open list would close
    const box = $("motor"), shown = JSON.stringify(motor);
    if (!motor || box.dataset.shown === shown) return;
    box.dataset.shown = shown;
    box.hidden = false;
    box.replaceChildren(...motorView(motor));
  },
};
