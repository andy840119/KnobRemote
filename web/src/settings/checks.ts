// What stops the settings from being applied, and warnings. The device checks again.
import { t } from "../common/i18n";
import type { Action, Control, InfoItem, Page, Panel, ShadeItem } from "./model";
import { BACK, collide, domainsOf, MAX_TIMER_SECONDS, PROPERTIES, RUNNABLE, SOURCES, TYPES } from "./model";
import { store } from "./store";

export const ERRORS: Partial<Record<string, string>> = {
  entity_missing: t("validation.entity_missing"),
  entity_invalid: t("validation.entity_invalid"),
  entity_type: t("validation.entity_type"),
  action_missing: t("validation.action_missing"),
  action_invalid: t("validation.action_invalid"),
  range_invalid: t("validation.range_invalid"),
  property_missing: t("validation.property_missing"),
  options_missing: t("validation.options_missing"),
  no_panel: t("validation.no_panel"),
  too_many_pages: t("validation.too_many_pages"),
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
