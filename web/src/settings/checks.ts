// What stops the settings from being applied, and warnings. The device checks again.
import { t } from "../common/i18n";
import type { ShadeItem } from "./model";
import { store } from "./store";

export const ERRORS: Partial<Record<string, string>> = {
  type_unknown: t("validation.type_unknown"),
  too_many_shade_items: t("validation.too_many_shade_items"),
  json_invalid: t("validation.json_invalid"),
  name_invalid: t("validation.name_invalid"),
  save_failed: t("validation.save_failed"),
  too_big: t("validation.too_big"),
};

export const validHostName = (name: string) => name.length <= 31 && /^[a-z0-9]([a-z0-9-]*[a-z0-9])?$/.test(name);
export function shadeError(item: ShadeItem): string | null {
  return store.deviceErrors.find((e) => e.where === item.id)?.code ?? null;
}
