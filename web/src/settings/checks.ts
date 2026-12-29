// What stops the settings from being applied, and warnings. The device checks again.
import { t } from "../common/i18n";
import type { Action, Control, InfoItem, Page, Panel } from "./model";
import { BACK, collide, domainsOf, PROPERTIES, RUNNABLE, SOURCES, TYPES } from "./model";
import { store } from "./store";

export const ERRORS: Partial<Record<string, string>> = {
  entity_missing: t("還沒有填 Entity ID"),
  entity_invalid: t("Entity ID 的格式不對，例如 light.bedroom"),
  entity_type: t("Entity ID 的類型不符合這個元件"),
  action_missing: t("還沒有填 HA action"),
  action_invalid: t("HA action 的格式不對，例如 light.toggle"),
  range_invalid: t("最大值要大於最小值，每格的變化量要大於 0"),
  property_missing: t("還沒有選擇要調整的項目"),
  options_missing: t("還沒有輸入可以選的文字"),
  type_unknown: t("這個版本不支援這種元件"),
  no_panel: t("這個 page 沒有 panel"),
  too_many_pages: t("Page 最多 20 個"),
  json_invalid: t("設定檔的格式不對"),
  name_invalid: t("裝置名稱只能用小寫英文、數字和連字號，而且不能用連字號開頭或結尾"),
  save_failed: t("裝置儲存失敗，可能是空間不足"),
  too_big: t("設定太大，裝置放不下"),
};

export const validHostName = (name: string) => name.length <= 31 && /^[a-z0-9]([a-z0-9-]*[a-z0-9])?$/.test(name);
const ID_PATTERN = /^[a-z0-9_]+\.[a-z0-9_]+$/;
const domain = (id: string) => id.split(".")[0];

function checkAction(action: Action) {
  if (action.entity && !ID_PATTERN.test(action.entity)) return "entity_invalid";
  if (!action.name) return action.entity && RUNNABLE.includes(domain(action.entity)) ? null : "action_missing";
  return ID_PATTERN.test(action.name) ? null : "action_invalid";
}
function checkEntity(id: string, domains: string[]) {
  if (!id) return "entity_missing";
  if (!ID_PATTERN.test(id)) return "entity_invalid";
  return domains.includes(domain(id)) ? null : "entity_type";
}
/** The first problem of a control that stops the settings from being applied. The device checks again. */
export function controlError(c: Control): string | null {
  const fromDevice = store.deviceErrors.find((e) => e.where === c.id);
  let code: string | null = null;
  if (c.type === "button") code = checkAction(c.action);
  else if (c.type === "plus_minus") code = checkAction(c.up) || checkAction(c.down);
  else if (!(c.type in TYPES)) code = "type_unknown";
  else {
    if (c.type === "slider") {
      if (!PROPERTIES[c.property]) code = "property_missing";
      else if (!(c.max > c.min) || !(c.step > 0)) code = "range_invalid";
    } else if (c.type === "select" && !SOURCES[c.source ?? "option"]) code = "property_missing";
    else if (c.type === "text_select" && !c.options.length) code = "options_missing";
    // Any entity has attributes
    const domains = c.type === "sensor" && c.attribute && ID_PATTERN.test(c.entity) ? [domain(c.entity)] : domainsOf(c);
    code ||= checkEntity(c.entity, domains);
  }
  return code || fromDevice?.code || null;
}
/** Any entity can be shown */
export function itemError(item: InfoItem): string | null {
  const fromDevice = store.deviceErrors.find((e) => e.where === item.id);
  return (item.type === "value" && (!item.entity ? "entity_missing" : !ID_PATTERN.test(item.entity) && "entity_invalid")) || fromDevice?.code || null;
}
/** Controls that overlap another one or the back button. Only a warning. */
export function overlapping(p: Panel) {
  const bad = new Set<string>();
  p.controls.forEach((c, i) => {
    if (c.layout.type === "border" && collide(c.layout, BACK)) bad.add(c.id);
    for (const other of p.controls.slice(i + 1)) {
      if (c.layout.type !== other.layout.type) continue;
      if (c.layout.type === "center" || collide(c.layout, other.layout)) bad.add(c.id).add(other.id);
    }
  });
  return bad;
}
export function firstError(): { page: Page; panel?: Panel; control?: Control; item?: string } | null {
  for (const p of store.config.pages) {
    if (!p.panels.length) return { page: p };
    for (const pan of p.panels) for (const c of pan.controls) if (controlError(c)) return { page: p, panel: pan, control: c };
    if (p.info_own && controlError(p.info_own)) return { page: p, item: p.info_own.id };
    for (const item of p.info_items ?? []) if (itemError(item)) return { page: p, item: item.id };
  }
  return null;
}
