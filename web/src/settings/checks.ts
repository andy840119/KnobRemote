// What stops the settings from being applied, and warnings. The device checks again.
import { t } from "../common/i18n";
import type { ShadeItem } from "./model";
import { store } from "./store";

export const ERRORS: Partial<Record<string, string>> = {
  type_unknown: t("validation.type_unknown"),
  too_many_shade_items: t("validation.too_many_shade_items"),
  battery_invalid: t("validation.battery_invalid"),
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
  return store.deviceErrors.find((e) => e.where === item.id)?.code ?? null;
}
