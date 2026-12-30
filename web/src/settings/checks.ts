// What stops the settings from being applied, and warnings. The device checks again.
import { t } from "../common/i18n";
import { MAX_TIMER_SECONDS, type ShadeItem } from "./model";
import { store } from "./store";

export const ERRORS: Partial<Record<string, string>> = {
  type_unknown: t("validation.type_unknown"),
  too_many_shade_items: t("validation.too_many_shade_items"),
  battery_invalid: t("validation.battery_invalid"),
  time_missing: t("validation.time_missing"),
  timer_steps_invalid: t("validation.timer_steps_invalid"),
  json_invalid: t("validation.json_invalid"),
  name_invalid: t("validation.name_invalid"),
  save_failed: t("validation.save_failed"),
  too_big: t("validation.too_big"),
};

export const validHostName = (name: string) => name.length <= 31 && /^[a-z0-9]([a-z0-9-]*[a-z0-9])?$/.test(name);
/** As in config.cpp */
export function batteryError() {
  const { battery_empty: empty, battery_full: full } = store.config.system;
  if (!store.device.use_adc_battery_calculator || (empty === undefined && full === undefined)) return false;
  return empty === undefined || full === undefined || empty < 2500 || full > 4400 || full < empty + 100;
}
export function shadeError(item: ShadeItem): string | null {
  if (item.type === "timer" && item.seconds === 0) return "time_missing";
  return store.deviceErrors.find((e) => e.where === item.id)?.code ?? null;
}
/** The first part of the timer steps that is wrong. As TimeSteps::is_valid() */
export function stepsError(): { index: number; code: "timer_steps_invalid" } | null {
  const { steps } = store.config.timer;
  const index = steps.findIndex(({ until, step }, i) => step < 1 || until - (steps[i - 1]?.until ?? 0) < step || until > MAX_TIMER_SECONDS);
  return index < 0 ? null : { index, code: "timer_steps_invalid" };
}
