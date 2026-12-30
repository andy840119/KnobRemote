import { t } from "../../common/i18n";
import type { Motor, MotorType } from "../api";
import { $, h } from "../../common/dom";
import { send } from "../page";
import type { Test } from "./test";

const MOTOR_TYPES: Record<MotorType, string> = { linear: t("hardware_test.vibration.linear_motor"), rotating: t("hardware_test.vibration.rotating_motor") };
/** Some effects of the DRV2605, by number */
const EFFECTS: Record<number, string> = { 7: t("hardware_test.vibration.effects.soft_bump"), 1: t("hardware_test.vibration.effects.strong_click"), 4: t("hardware_test.vibration.effects.sharp_click"), 17: t("hardware_test.vibration.effects.strong_click_2"), 21: t("hardware_test.vibration.effects.medium_click"), 24: t("hardware_test.vibration.effects.sharp_tick"), 26: t("hardware_test.vibration.effects.light_tick"), 10: t("hardware_test.vibration.effects.double_click"), 14: t("hardware_test.vibration.effects.strong_buzz"), 47: t("hardware_test.vibration.effects.buzz"), 52: t("hardware_test.vibration.effects.pulsing") };

function resultText({ checking, ready, result, hz, type }: Motor) {
  const used = type === result ? t("hardware_test.vibration.applied") : t("hardware_test.vibration.other_chosen");
  if (checking) return t("hardware_test.vibration.checking");
  if (result === "linear") return t("hardware_test.vibration.is_linear", { hz: hz.join(t("hardware_test.vibration.hz_and")), result: used });
  if (result === "rotating") return t("hardware_test.vibration.is_rotating", { result: used });
  if (result === "unknown") return t("hardware_test.vibration.check_failed");
  if (result === "no_answer" || !ready) return t("hardware_test.vibration.no_answer");
  return t("hardware_test.vibration.not_checked");
}

function motorView(motor: Motor) {
  /** A list that sends the chosen value at once */
  const list = (name: string, command: string, names: Record<string, string>, chosen: string) =>
    h("label.field", {}, name, h("select", { disabled: motor.checking, onchange: (e: Event) => send(`${command} ${(e.target as HTMLSelectElement).value}`) },
      Object.entries(names).map(([id, text]) => h("option", { value: id, selected: id === chosen }, text))));
  const effect = (key: "short" | "long", name: string) =>
    list(name, `motor_${key}`, { [motor[key]]: t("hardware_test.vibration.effect", { number: motor[key] }), ...EFFECTS }, String(motor[key]));
  return [h("h2", {}, t("hardware_test.vibration.motor")), h("p.small", { role: "status" }, resultText(motor)),
    h("div", {}, h("button", { onclick: () => send("motor_check"), disabled: motor.checking }, t("hardware_test.vibration.check"))),
    list(t("hardware_test.vibration.type"), "motor_type", MOTOR_TYPES, motor.type),
    h("p.muted.small", {}, motor.calibrated ? t("hardware_test.vibration.calibrated") : t("hardware_test.vibration.not_calibrated")),
    effect("short", t("hardware_test.vibration.short")), effect("long", t("hardware_test.vibration.long")),
    h("p.muted.small", {}, t("hardware_test.vibration.choose_description"))];
}

export const vibration: Test = {
  name: t("common.vibration"),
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
