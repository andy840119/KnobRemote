// The info card of a page: what it shows, where, and its control
import { t } from "../common/i18n";
import { h, type Children } from "../common/dom";
import { controlError, ERRORS, itemError } from "./checks";
import { changed, hueField, numberField, selectField, textField } from "./fields";
import { closeDialog, dialog, grip, sortable } from "./lists";
import type { ControlType, InfoItem, Page } from "./model";
import { controlsOf, isReadOnly, mainControl, newControl, newId, newPanel, READ_ONLY, TYPE_HINTS, TYPES } from "./model";
import { controlProperties, iconPicker } from "./page";
import { automaticItems, titleOf } from "./preview";
import { admin, infoItem, page, store } from "./store";

const KINDS: Record<InfoItem["type"], string> = { icon: t("common.icon"), text: t("info_card.fixed_text"), value: t("info_card.entity_value") };
/** The sizes that the device has fonts for */
const SIZES: Record<InfoItem["type"], number[]> = { icon: [32, 36, 56, 72, 80, 96, 120], text: [24, 40], value: [24, 40, 64, 96] };
export const closestSize = (type: InfoItem["type"], size: number) =>
  SIZES[type].reduce((best, next) => (Math.abs(next - size) < Math.abs(best - size) ? next : best));

const nameOf = (item: InfoItem) => (item.type === "text" ? item.text : item.type === "value" ? item.entity : "") || KINDS[item.type];

/** Moves it towards the middle until all of it is in the round screen */
export function keepInside(item: InfoItem) {
  const half = (size: number) => size / 2, width = item.type === "icon" ? item.size : item.width, height = item.type === "icon" ? item.size : item.height;
  const outside = () => Math.hypot(Math.abs(item.x - 180) + half(width), Math.abs(item.y - 180) + half(height)) > 180;
  for (let i = 0; i < 400 && outside(); i++) {
    const x = item.x - 180, y = item.y - 180, away = Math.hypot(x, y);
    if (away < 1) {
      item.width *= 0.98;
      item.height *= 0.98;
    } else {
      item.x -= x / away;
      item.y -= y / away;
    }
  }
  for (const key of ["x", "y", "width", "height"] as const) item[key] = Math.round(item[key]);
}

function addItem(p: Page, type: InfoItem["type"]) {
  const item: InfoItem = { id: newId("i"), type, x: 180, y: 180, width: type === "text" ? 160 : 200, height: 48, size: type === "icon" ? 56 : 40, hue: type === "icon" ? null : -1,
    icon: type === "icon" ? "lightbulb" : "", text: type === "text" ? t("info_card.text") : "", entity: "", attribute: "", unit: "", decimals: null };
  p.info_items!.push(item);
  store.view.item = item.id;
  admin.render();
}

export function infoView() {
  return h("div.columns", {}, h("div.card", { id: "tree" }), h("div.middle", {}, h("div", { id: "preview" }), h("div", { id: "notes" })),
    h("div.card", { id: "properties" }, properties(page()!)));
}

export function infoTree(): Children[] {
  const p = page()!, items = p.info_items;
  const out: Children[] = [h("h2", {}, t("info_card.content")),
    selectField(t("info_card.layout"), items ? "free" : "auto", [["auto", t("info_card.automatic")], ["free", t("info_card.custom")]], (mode) => {
      p.info_items = mode === "free" ? automaticItems(p) : null;
      store.view.item = p.info_items?.[0]?.id;
      admin.render();
    })];
  if (!items) out.push(h("p.muted.small", {}, t("info_card.automatic_description")));
  else {
    out.push(items.map((item) => {
      const error = itemError(item);
      return sortable(h("div.row.item" + (item.id === store.view.item ? ".selected" : ""), {},
        h("button.name", { onclick: () => { store.view.item = item.id; admin.render(); } }, nameOf(item)),
        error && h("span.bad", { title: ERRORS[error] }, "!")), items, item, grip());
    }), h("div.actions-left", {}, (Object.keys(KINDS) as InfoItem["type"][]).map((type) => h("button.small", { onclick: () => addItem(p, type) }, `+ ${KINDS[type]}`))));
  }
  const own = p.info_own, chosen = p.info_control ?? "";
  out.push(h("h2", {}, "Control"), h("p.muted.small", {}, t("info_card.control_description")),
    selectField(t("info_card.choose"), chosen, [["", t("info_card.main_control")], ...controlsOf(p).filter((c) => !isReadOnly(c)).map((c): [string, string] =>
      [c.id, c === own ? t("info_card.only_here", { name: titleOf(c) }) : titleOf(c)])], (id) => { p.info_control = id || null; store.view.item = id && id === own?.id ? id : store.view.item; admin.render(); }),
    own ? h("div.row.item" + (own.id === store.view.item ? ".selected" : ""), {}, h("button.name", { onclick: () => { store.view.item = own.id; admin.render(); } }, t("info_card.only_here", { name: titleOf(own) })),
      controlError(own) && h("span.bad", {}, "!"),
      h("button.small.danger", { onclick: () => { if (p.info_control === own.id) p.info_control = null; p.info_own = null; store.view.item = undefined; admin.render(); } }, t("common.delete")))
      : h("button", { onclick: () => addOwn(p) }, t("info_card.add_control_button")));
  return out;
}

function addOwn(p: Page) {
  const types = (Object.keys(TYPES) as ControlType[]).filter((type) => !READ_ONLY.includes(type));
  dialog(t("info_card.add_control"), h("div.choices", {}, types.map((type) => h("button.choice", { onclick: () => {
    p.info_own = newControl(type, newPanel());
    p.info_control = store.view.item = p.info_own.id;
    closeDialog();
    admin.render();
  } }, h("b", {}, TYPES[type]), h("br", {}), h("span.muted.small", {}, TYPE_HINTS[type])))), h("div.actions", {}, h("button", { onclick: closeDialog }, t("common.cancel"))));
}

function properties(p: Page): Children[] {
  if (p.info_own && store.view.item === p.info_own.id) return controlProperties(p.info_own);
  const item = infoItem();
  if (!item) return [h("p.muted", {}, p.info_items ? t("info_card.nothing_selected") : t("info_card.shows_state_of", { name: titleOf(p.info_own && p.info_control === p.info_own.id ? p.info_own : mainControl(p.panels[0]) ?? p.info_own ?? newControl("button", newPanel())) }))];
  const limits = { min: 0, max: 360, step: 1 }, out: Children[] = [h("h3", {}, KINDS[item.type])];
  if (item.type === "icon") out.push(iconPicker(item, false));
  if (item.type === "text") out.push(textField(t("info_card.text"), item, "text", { maxLength: 80 }));
  if (item.type === "value") {
    out.push(textField("Entity ID", item, "entity", { placeholder: "sensor.bedroom_humidity" }),
      textField(t("control.attribute"), item, "attribute", { maxLength: 60, placeholder: t("control.attribute_empty") }),
      textField(t("control.unit"), item, "unit", { maxLength: 8, placeholder: t("control.unit_from_ha") }),
      selectField(t("control.decimals"), String(item.decimals ?? ""), [["", t("control.decimals_from_ha")], ["0", "0"], ["1", "1"], ["2", "2"], ["3", "3"]],
        (value) => { item.decimals = value === "" ? null : Number(value); changed(); }));
  }
  out.push(h("h3", {}, t("info_card.place_and_size")), numberField("X", item, "x", limits, "info-x"), numberField("Y", item, "y", limits, "info-y"));
  if (item.type !== "icon") out.push(numberField(t("info_card.width"), item, "width", { ...limits, min: 10 }, "info-width"), numberField(t("info_card.height"), item, "height", { ...limits, min: 10 }, "info-height"));
  const size = selectField(item.type === "icon" ? t("info_card.icon_size") : t("info_card.text_size"), String(closestSize(item.type, item.size)), SIZES[item.type].map((s): [string, string] => [String(s), String(s)]),
    (value) => { item.size = Number(value); keepInside(item); admin.render(); });
  out.push(size, h("h3", {}, t("theme.title")), hueField(t("info_card.color"), item, t("theme.same_as_page")),
    h("div.actions", {}, h("button", { onclick: () => {
      const copy = { ...item, id: newId("i"), y: item.y + 30 };
      keepInside(copy);
      p.info_items!.push(copy);
      store.view.item = copy.id;
      admin.render();
    } }, t("common.copy")), h("button.danger", { onclick: () => { p.info_items = p.info_items!.filter((other) => other !== item); store.view.item = undefined; admin.render(); } }, t("common.delete"))));
  return out;
}
