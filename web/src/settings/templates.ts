// Control groups and panel templates: several controls at once
import { t } from "../common/i18n";
import type { Action, Control, ControlType, Group, GroupKind, Layout, Panel, Property } from "./model";
import { newId, newPanel, PROPERTIES } from "./model";

const at = (angle: number, width = 100): Layout => ({ type: "border", angle, width });
const center: Layout = { type: "center", angle: 0, width: 60 };
const make = (type: ControlType, name: string, icon: string, layout: Layout, rest: object) =>
  ({ id: newId("c"), type, name, icon, hue: null, layout: { ...layout }, ...rest }) as Control;
function slider(name: string, icon: string, property: Property, layout: Layout) {
  const [, , min, max, step, unit] = PROPERTIES[property];
  return make("slider", name, icon, layout, { entity: "", property, min, max, step, unit, immediate: true });
}

export const GROUPS: Record<GroupKind, { name: string; hint: string; domain: string; controls: () => Control[] }> = {
  lights: { name: t("templates.lights_group"), hint: t("templates.lights_group_description"), domain: "light", controls: () => [
    slider(t("common.brightness"), "brightness-6", "brightness", at(0)),
    make("switch", "", "lightbulb", center, { entity: "" }),
    slider(t("templates.color_temperature"), "thermometer", "color_temp", at(260)),
    make("color", t("info_card.color"), "", at(100), { entity: "", immediate: true })] },
  climate: { name: t("templates.climate_group"), hint: t("templates.climate_group_description"), domain: "climate", controls: () => [
    slider(t("templates.target_temperature"), "thermometer", "temperature", at(0)),
    make("sensor", t("templates.current_temperature"), "thermometer", center, { entity: "", attribute: "current_temperature", unit: "°C", decimals: 1 }),
    make("select", t("templates.mode"), "snowflake", at(260), { entity: "", source: "hvac_mode", immediate: true }),
    make("select", t("templates.fan_speed"), "fan", at(100), { entity: "", source: "fan_mode", immediate: true })] },
};
export function addGroup(p: Panel, kind: GroupKind): Group {
  const group: Group = { id: newId("g"), kind, entity: "" };
  (p.groups ??= []).push(group);
  p.controls.push(...GROUPS[kind].controls().map((c) => ({ ...c, group: group.id })));
  return group;
}
export function setGroupEntity(p: Panel, group: Group, entity: string) {
  group.entity = entity;
  for (const c of p.controls) if (c.group === group.id && "entity" in c) c.entity = entity;
}

const run = (): Action => ({ name: "", entity: "", data: {} });
const button = (name: string, icon: string, angle: number) => make("button", name, icon, at(angle, 50), { action: run() });
export const TEMPLATES: { name: string; hint: string; fill: (p: Panel) => void }[] = [
  { name: t("templates.empty"), hint: t("templates.empty_description"), fill: () => {} },
  { name: t("templates.light"), hint: "Lights：" + GROUPS.lights.hint, fill: (p) => { addGroup(p, "lights"); } },
  { name: t("templates.air_conditioner"), hint: "Climate：" + GROUPS.climate.hint, fill: (p) => { addGroup(p, "climate"); } },
  { name: t("templates.ceiling_light_remote"), hint: t("templates.ceiling_light_remote_description"), fill: (p) => {
    p.controls.push(make("plus_minus", t("common.brightness"), "brightness-6", center, { up: run(), down: run() }),
      make("plus_minus", t("templates.color_temperature"), "thermometer", at(0, 60), { up: run(), down: run() }),
      button(t("templates.on"), "lightbulb-on", 55), button(t("templates.mode"), "sync", 105), button(t("templates.night_light"), "lightbulb-night", 255), button(t("templates.off"), "lightbulb-off", 305));
  } },
];
export function panelFromTemplate(index: number, name: string): Panel {
  const p = { ...newPanel(), name };
  TEMPLATES[index].fill(p);
  return p;
}
