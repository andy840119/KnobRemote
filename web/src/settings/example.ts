// Settings for trying the page without a device
import type { Action, Config, Control, ControlType, Layout, Property } from "./model";
import { EMPTY, PROPERTIES } from "./model";

export function example(): Config {
  const c = (id: string, type: ControlType, name: string, icon: string, layout: Layout, rest: object) => ({ id, type, name, icon, hue: null, layout, ...rest }) as Control;
  const at = (angle: number, width = 100): Layout => ({ type: "border", angle, width });
  const center: Layout = { type: "center", angle: 0, width: 60 };
  const slider = (entity: string, property: Property) => { const [, , min, max, step, unit] = PROPERTIES[property]; return { entity, property, min, max, step, unit, immediate: true }; };
  const run = (entity: string, name = "", data = {}): Action => ({ name, entity, data });
  return { ...EMPTY(), pages: [
    { id: "p1", name: "臥室燈", hue: 45, info_control: null, panels: [{ id: "n1", name: "Panel 1", controls: [
      c("c1", "slider", "亮度", "brightness-6", at(330, 80), slider("light.bedroom", "brightness")),
      c("c2", "switch", "臥室燈", "lightbulb", center, { entity: "light.bedroom" }),
      c("c3", "slider", "色溫", "thermometer", at(250, 80), { ...slider("light.bedroom", "color_temp"), immediate: false }),
      c("c4", "button", "電影模式", "movie-open", at(100, 60), { hue: 280, action: run("script.movie_mode") }),
      c("c11", "color", "顏色", "", at(40, 60), { entity: "light.bedroom", immediate: true }) ] }] },
    { id: "p2", name: "冷氣", hue: 200, info_control: null, panels: [{ id: "n2", name: "Panel 1", controls: [
      c("c5", "slider", "目標溫度", "thermometer", at(0, 120), slider("climate.bedroom", "temperature")),
      c("c12", "select", "模式", "snowflake", at(270, 60), { entity: "climate.bedroom", source: "hvac_mode", immediate: true }),
      c("c13", "sensor", "濕度", "water-percent", at(90, 60), { entity: "sensor.bedroom_humidity", unit: "%", decimals: 0 }),
      c("c6", "button", "關閉冷氣", "power", center, { action: run("climate.bedroom", "climate.turn_off") }) ] }] },
    { id: "p3", name: "吸頂燈", hue: 45, info_control: null, panels: [{ id: "n3", name: "Panel 1", controls: [
      c("c7", "plus_minus", "亮度", "brightness-6", center, { up: run("script.ceiling_brighter"), down: run("script.ceiling_darker") }),
      c("c8", "button", "開", "lightbulb-on", at(300, 60), { action: run("button.ceiling_on") }),
      c("c9", "button", "小夜燈", "lightbulb-night", at(0, 60), { action: run("button.ceiling_night") }),
      c("c10", "button", "關", "lightbulb-off", at(60, 60), { action: run("button.ceiling_off") }) ] }] } ] };
}
