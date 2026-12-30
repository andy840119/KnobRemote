// What stops the settings from being applied, and warnings. The device checks again.
import { t } from "../common/i18n";
import type { ShadeItem } from "./model";
import { store } from "./store";

export const ERRORS: Partial<Record<string, string>> = {
  type_unknown: t("這個版本不支援這種元件"),
  too_many_shade_items: t("下拉欄最多 10 個項目"),
  json_invalid: t("設定檔的格式不對"),
  name_invalid: t("裝置名稱只能用小寫英文、數字和連字號，而且不能用連字號開頭或結尾"),
  save_failed: t("裝置儲存失敗，可能是空間不足"),
  too_big: t("設定太大，裝置放不下"),
};

export const validHostName = (name: string) => name.length <= 31 && /^[a-z0-9]([a-z0-9-]*[a-z0-9])?$/.test(name);
export function shadeError(item: ShadeItem): string | null {
  return store.deviceErrors.find((e) => e.where === item.id)?.code ?? null;
}
