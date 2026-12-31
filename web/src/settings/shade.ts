// The pull-down shade of the device: its settings and tools
import { $, h, svg, type Children } from "../common/dom";
import { DEMO } from "../common/demo";
import { arc, C, text } from "../common/drawing";
import { t } from "../common/i18n";
import { ERRORS, shadeError } from "./checks";
import { look, optionColor, palette } from "./colors";
import { hueField, numberField, selectField, textField } from "./fields";
import { SHADE_ICONS } from "virtual:icons";
import { closeDialog, confirmDelete, dialog, grip, sortable } from "./lists";
import { MAX_SHADE_ITEMS, newId, newTimer, type ShadeItem, type ShadeType, type Timer } from "./model";
import { iconPicker } from "./page";
import { fit, glyph } from "./preview";
import { admin, shadeItem, store } from "./store";

/** As look_of() in remote.cpp */
const LOOKS: Record<ShadeType, [name: string, hint: string, icon: string, hue: number]> = {
  settings: [t("common.settings"), t("shade.items.settings.description"), "cog", -1],
  brightness: [t("common.brightness"), t("shade.items.brightness.description"), "brightness-6", 45],
  screen_off: [t("common.screen_off"), t("shade.items.screen_off.description"), "sleep", 250],
  vibration: [t("common.vibration"), t("shade.items.vibration.description"), "vibrate", 320],
  sound: [t("common.volume"), t("shade.items.volume.description"), "volume-high", 175],
  address: [t("shade.items.address.name"), t("shade.items.address.description"), "web", 130],
  timer: [t("common.countdown"), "", "timer-outline", 210],
};
/** Without the ones of the settings */
const TIMER_ICONS = Object.fromEntries(Object.entries(SHADE_ICONS).filter(([name]) => name === LOOKS.timer[2] || !Object.values(LOOKS).some((look) => look[2] === name)));

const two = (number: number) => String(number).padStart(2, "0");
const clock = (seconds: number) => (seconds < 3600 ? two(Math.floor(seconds / 60)) : `${Math.floor(seconds / 3600)}:${two(Math.floor(seconds / 60) % 60)}`) + `:${two(seconds % 60)}`;
const nameOf = (item: ShadeItem) => (item.type === "timer" && item.name) || LOOKS[item.type]?.[0] || item.type;
const iconOf = (item: ShadeItem) => (item.type === "timer" && SHADE_ICONS[item.icon] ? item.icon : LOOKS[item.type]?.[2]);
const hueOf = (item: ShadeItem) => (item.type === "timer" ? item.hue : null) ?? LOOKS[item.type]?.[3] ?? -1;
/** The device leaves out what it has no part for */
const isMissing = (type: ShadeType) => (type === "sound" && !store.device.speaker) || (type === "vibration" && !store.device.vibration);

/** What is below the icon on the device */
function valueOf(item: ShadeItem) {
  const { system } = store.config, seconds = system.screen_timeout;
  switch (item.type) {
    case "brightness": return `${system.brightness}%`;
    case "screen_off": return !seconds ? t("shade.preview.never") : seconds % 60 ? t("common.duration_seconds", { count: seconds }) : t("common.duration_minutes", { count: seconds / 60 });
    case "vibration": return system.vibration ? t("common.on") : t("common.off");
    case "sound": return system.volume ? `${system.volume}%` : t("common.muted");
    case "timer": return item.name || clock(item.seconds ?? 300);
    default: return nameOf(item);
  }
}

export function shadeView() {
  return h("div.columns", {}, h("div.card", {}, h("h2", {}, t("shade.title")),
      h("p.muted.small", {}, t("shade.description")), !DEMO && h("p.muted.small", {}, t("shade.follows_device")), h("div", { id: "shade-list" })),
    h("div.middle", {}, h("div", { id: "preview" }), h("div", { id: "notes" })), h("div.card", { id: "properties" }, properties()));
}

export function shadeRows(): HTMLElement[] {
  const { shade } = store.config, full = shade.length >= MAX_SHADE_ITEMS;
  return [...shade.map((item, i) => {
    const error = shadeError(item), detail = item.type === "timer" && item.seconds !== null ? clock(item.seconds) : "";
    return sortable(h("div.row.item" + (item === shadeItem() ? ".selected" : ""), {}, h("span.number", {}, String(i + 1)),
      h("button.name", { onclick: () => { store.view.shade = item.id; admin.render(); } }, nameOf(item)), h("span.muted.small", {}, detail),
      error ? h("span.bad", { title: ERRORS[error] ?? error }, "!") : isMissing(item.type) && h("span.warned", { title: t("shade.not_supported") }, "!")),
    shade, item, grip());
  }), h("button", { disabled: full, onclick: addItem }, full ? t("shade.max_items") : t("shade.add_item_button"))];
}

function addItem() {
  const { shade } = store.config;
  const choice = (name: string, hint: string, item: () => ShadeItem) => h("button.choice", { onclick: () => {
    const added = item();
    shade.push(added);
    store.view.shade = added.id;
    closeDialog();
    admin.render();
  } }, h("b", {}, name), h("br", {}), h("span.muted.small", {}, hint));
  // A setting twice would only be confusing
  const left = (Object.keys(LOOKS) as ShadeType[]).filter((type) => type !== "timer" && !isMissing(type) && !shade.some((item) => item.type === type)) as Exclude<ShadeType, "timer">[];
  dialog(t("shade.add_item"), h("div.choices", {}, h("h3", {}, t("shade.tools")),
      choice(t("shade.items.timer_fixed.name"), t("shade.items.timer_fixed.description"), () => newTimer(newId("s"), 300)),
      choice(t("common.countdown"), t("shade.items.timer.description"), () => newTimer(newId("s"))),
      left.length > 0 && h("h3", {}, t("common.settings")), left.map((type) => choice(LOOKS[type][0], LOOKS[type][1], () => ({ id: newId("s"), type })))),
    h("div.actions", {}, h("button", { onclick: closeDialog }, t("common.cancel"))));
}

function timerFields(timer: Timer): Children[] {
  // Three fields for one number
  const part = (unit: number, count: number) => ({
    get value() { return Math.floor((timer.seconds ?? 0) / unit) % count; },
    set value(value) { timer.seconds = (timer.seconds ?? 0) + (value - this.value) * unit; },
  });
  return [textField(t("common.name"), timer, "name", { placeholder: t("shade.timer.name_optional"), maxLength: 20 }),
    h("p.muted.small", {}, t("shade.timer.name_length")),
    selectField(t("common.time"), timer.seconds === null ? "free" : "fixed", [["fixed", t("shade.timer.fixed_time")], ["free", t("shade.timer.choose_on_device")]], (value) => { timer.seconds = value === "free" ? null : 300; admin.render(); }),
    timer.seconds !== null && [numberField(t("shade.timer.hours"), part(3600, 24), "value", { min: 0, max: 23, step: 1 }), numberField(t("shade.timer.minutes"), part(60, 60), "value", { min: 0, max: 59, step: 1 }), numberField(t("common.seconds"), part(1, 60), "value", { min: 0, max: 59, step: 1 })],
    h("p.muted.small", {}, timer.seconds === null ? t("shade.timer.choose_description") : t("shade.timer.fixed_description")),
    h("h3", {}, t("common.icon")), iconPicker(timer, true, TIMER_ICONS), h("h3", {}, t("theme.title")), hueField(t("shade.timer.color"), timer, t("common.default"))];
}

function properties(): Children[] {
  const item = shadeItem(), { shade } = store.config;
  if (!item) return [h("p.muted", {}, t("shade.empty"))];
  return [h("h3", {}, LOOKS[item.type]?.[0] ?? item.type), item.type === "timer" ? timerFields(item) : h("p.muted.small", {}, LOOKS[item.type]?.[1]),
    h("div.actions", {}, h("button.danger", { onclick: () => confirmDelete(nameOf(item), () => {
      store.view.shade = shade[shade.indexOf(item) + 1]?.id;
      shade.splice(shade.indexOf(item), 1);
    }) }, t("common.delete")))];
}

/** The same numbers as in knob_ui/theme.h */
const TOP = 90, ROW = 92, ROW_END = 266, STEP = 136, LINES = [-150, 88, 272, 510];

export function drawShadePreview() {
  const items = store.config.shade.filter((item) => !isMissing(item.type)), chosen = shadeItem(), notes: HTMLElement[] = [];
  const shown: ShadeItem[] = items.length ? items : [{ id: "", type: "settings" }];
  const at = Math.max(0, shown.findIndex((item) => item === chosen)), error = chosen && shadeError(chosen);
  const { bg, text: front, muted } = look();
  const inside = svg("g", { "clip-path": "url(#shade-screen)" }, svg("rect", { width: 360, height: 360, fill: bg }),
    svg("rect", { width: 360, height: TOP, fill: palette(hueOf(shown[at])).inactive }));
  const x = (line: number, y: number) => line + (C - y) / 3;
  for (const i of [at - 1, at, at + 1]) {
    const item = shown[i], from = LINES[i - at + 1], to = LINES[i - at + 2], middle = C + (i - at) * STEP;
    if (!item) continue;
    const part = svg("g", { class: "part", "data-item": item.id },
      svg("path", { d: `M${x(from, ROW)} ${ROW}L${x(to, ROW)} ${ROW}L${x(to, ROW_END)} ${ROW_END}L${x(from, ROW_END)} ${ROW_END}Z`,
        fill: optionColor(hueOf(item), i === at ? 0.3 : 0.08), stroke: bg, "stroke-width": 2 }));
    if (i === at) part.append(glyph(iconOf(item), middle, 148, 76, palette(hueOf(item)).line, SHADE_ICONS), text(middle, 220, 40, front, fit(valueOf(item), 40, 176)));
    else part.append(glyph(iconOf(item), middle, C, 44, muted, SHADE_ICONS));
    inside.append(part);
  }
  inside.append(text(C, 62, 40, front, "21:30"));
  for (let i = 0; i < shown.length && shown.length > 1; i++) {
    const angle = (i - (shown.length - 1) / 2) * 9, half = i === at ? 3 : 1.5;
    inside.append(arc(angle - half, angle + half, 180, i === at ? 26 : 16, i === at ? front : muted));
  }
  const picture = svg("svg", { viewBox: "-6 -6 372 372", class: "screen preview", role: "img", "aria-label": t("shade.preview.title") },
    svg("clipPath", { id: "shade-screen" }, svg("circle", { cx: C, cy: C, r: 180 })),
    svg("circle", { cx: C, cy: C, r: 184, fill: bg, stroke: "#6b737d", "stroke-width": 2 }), inside);
  picture.addEventListener("click", (event) => {
    const id = (event.target as Element).closest<SVGElement>("[data-item]")?.dataset.item;
    if (id && id !== chosen?.id) { store.view.shade = id; admin.render(); }
  });
  $("preview").replaceChildren(picture);
  if (error) notes.push(h("p.message.error", {}, `${nameOf(chosen)}${t("common.colon")}${ERRORS[error] ?? error}`));
  else if (chosen && isMissing(chosen.type)) notes.push(h("p.message", {}, t("shade.not_supported")));
  else notes.push(h("p.muted.small", {}, t("shade.timer.name_description")));
  $("notes").replaceChildren(...notes);
}
