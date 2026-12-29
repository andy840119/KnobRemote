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
  lights: { name: t("Lights 燈光"), hint: t("亮度、開關、色溫和顏色"), domain: "light", controls: () => [
    slider(t("亮度"), "brightness-6", "brightness", at(0)),
    make("switch", "", "lightbulb", center, { entity: "" }),
    slider(t("色溫"), "thermometer", "color_temp", at(260)),
    make("color", t("顏色"), "", at(100), { entity: "", immediate: true })] },
  climate: { name: t("Climate 空調"), hint: t("目標溫度、目前溫度、模式和風速"), domain: "climate", controls: () => [
    slider(t("目標溫度"), "thermometer", "temperature", at(0)),
    make("sensor", t("目前溫度"), "thermometer", center, { entity: "", attribute: "current_temperature", unit: "°C", decimals: 1 }),
    make("select", t("模式"), "snowflake", at(260), { entity: "", source: "hvac_mode", immediate: true }),
    make("select", t("風速"), "fan", at(100), { entity: "", source: "fan_mode", immediate: true })] },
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
  { name: t("空白"), hint: t("自己加入 control"), fill: () => {} },
  { name: t("燈光"), hint: "Lights：" + GROUPS.lights.hint, fill: (p) => { addGroup(p, "lights"); } },
  { name: t("空調"), hint: "Climate：" + GROUPS.climate.hint, fill: (p) => { addGroup(p, "climate"); } },
  { name: t("吸頂燈遙控器"), hint: t("適合紅外線或 2.4G 遙控器：開、關、小夜燈、切換模式、亮度和色溫的增減"), fill: (p) => {
    p.controls.push(make("plus_minus", t("亮度"), "brightness-6", center, { up: run(), down: run() }),
      make("plus_minus", t("色溫"), "thermometer", at(0, 60), { up: run(), down: run() }),
      button(t("開"), "lightbulb-on", 55), button(t("模式"), "sync", 105), button(t("小夜燈"), "lightbulb-night", 255), button(t("關"), "lightbulb-off", 305));
  } },
];
export function panelFromTemplate(index: number, name: string): Panel {
  const p = { ...newPanel(), name };
  TEMPLATES[index].fill(p);
  return p;
}
