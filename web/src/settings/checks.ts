// What stops the settings from being applied, and warnings. The device checks again.
import { t } from "../common/i18n";
import type { ShadeItem } from "./model";
import { store } from "./store";

export const ERRORS: Partial<Record<string, string>> = {
  type_unknown: t("這個版本不支援這種元件"),
  too_many_shade_items: t("下拉欄最多 10 個項目"),
  battery_invalid: t("電壓要在 2.5 到 4.4 V 之間，而且 100% 至少比 0% 高 0.1 V"),
  json_invalid: t("設定檔的格式不對"),
  name_invalid: t("裝置名稱只能用小寫英文、數字和連字號，而且不能用連字號開頭或結尾"),
  save_failed: t("裝置儲存失敗，可能是空間不足"),
  too_big: t("設定太大，裝置放不下"),
};

export const validHostName = (name: string) => name.length <= 31 && /^[a-z0-9]([a-z0-9-]*[a-z0-9])?$/.test(name);
/** As in config.cpp */
export function batteryError() {
  const { battery_empty: empty, battery_full: full } = store.config.system;
  return empty < 2500 || full > 4400 || full < empty + 100;
}
export function shadeError(item: ShadeItem): string | null {
  return store.deviceErrors.find((e) => e.where === item.id)?.code ?? null;
}
