// One page: its panels and controls, and its info card
import { t } from "../common/i18n";
import { h, svg, type Children } from "../common/dom";
import { controlError, ERRORS, overlapping } from "./checks";
import { actionFields, changed, field, hueField, numberField, selectField, textField } from "./fields";
import { ICONS } from "virtual:icons";
import { closeDialog, confirmDelete, dialog, grip, rename, sortable } from "./lists";
import type { Control, ControlType, Group, GroupKind, Panel, Property, Source } from "./model";
import { copyControl, copyPanel, domainsOf, dropEmptyGroups, groupOf, newControl, newPanel, PROPERTIES, READ_ONLY, SOURCES, TYPE_HINTS, TYPES, unitsOf } from "./model";
import { showState, titleOf } from "./preview";
import { admin, control, page, panel, store } from "./store";
import { addGroup, GROUPS, panelFromTemplate, setGroupEntity, TEMPLATES } from "./templates";

export function panelsView() {
  return h("div.columns", {}, h("div.card", { id: "tree" }), h("div.middle", {}, h("div", { id: "preview" }), h("div", { id: "notes" })),
    h("div.card", { id: "properties" }, properties()));
}
export function tree() {
  const p = page()!;
  const out: HTMLElement[] = [h("h2", {}, "Panel")];
  for (const pan of p.panels) {
    const open = pan.id === store.view.panel, problems = overlapping(pan);
    out.push(sortable(h("div.row", {},
      h("button.name", { "aria-expanded": String(open), onclick: () => { store.view.panel = pan.id; store.view.control = pan.controls[0]?.id; admin.render(); } }, pan.name),
      !open && h("span.muted", {}, "›")), p.panels, pan, grip()));
    if (!open) continue;
    const units = unitsOf(pan), sort = () => { pan.controls = units.flatMap((unit) => unit.controls); };
    const row = <T extends { id: string }>(c: Control, list: T[], item: T) => {
      const error = controlError(c);
      return sortable(h("div.row.item" + (c.id === store.view.control ? ".selected" : ""), {}, h("span.number", {}, String(pan.controls.indexOf(c) + 1)),
        h("button.name", { onclick: () => { store.view.control = c.id; admin.render(); } }, titleOf(c)),
        error ? h("span.bad", { title: ERRORS[error] ?? error }, "!") : problems.has(c.id) && h("span.warned", { title: t("panel.overlapping") }, "!")),
      list, item, grip(), sort);
    };
    out.push(h("div.panel-items", {}, h("div.actions-left", {},
        h("button.small", { onclick: () => rename(pan, t("panel.rename_title")) }, t("panel.rename")),
        h("button.small", { onclick: () => {
        const copy = { ...copyPanel(pan), name: t("panel.copy_name", { name: pan.name }) };
        p.panels.splice(p.panels.indexOf(pan) + 1, 0, copy);
        openPanel(copy);
      } }, t("common.copy")),
        h("button.small.danger", { onclick: () => confirmDelete(pan.name, () => { p.panels.splice(p.panels.indexOf(pan), 1); store.view.panel = p.panels[0]?.id; store.view.control = null; }) }, t("common.delete"))),
      units.map((unit) => unit.group
      ? sortable(h("div.group", {}, h("span.group-name", {}, GROUPS[unit.group.kind].name), h("div.group-items", {}, unit.controls.map((c) => row(c, unit.controls, c)))),
        units, unit, grip(), sort)
      : row(unit.controls[0], units, unit)),
      h("div.actions-left", {}, h("button", { onclick: () => addControl(pan) }, t("panel.add_control_button")),
        store.clipboard && h("button", { onclick: () => {
          const c = copyControl(store.clipboard!);
          pan.controls.push(c);
          store.view.control = c.id;
          admin.render();
        } }, t("panel.paste", { name: titleOf(store.clipboard) })))));
  }
  out.push(h("button", { onclick: () => chooseTemplate(t("panel.add_panel"), (index) => {
    const pan = panelFromTemplate(index, newPanel(p).name);
    p.panels.push(pan);
    openPanel(pan);
  }) }, t("panel.add_panel_button")));
  return out;
}
function openPanel(pan?: Panel) {
  store.view.panel = pan?.id;
  store.view.control = pan?.controls[0]?.id;
  admin.render();
}
/** A new panel can start with controls */
export function chooseTemplate(title: string, use: (index: number) => void) {
  dialog(title, h("div.choices", {}, TEMPLATES.map(({ name, hint }, i) => h("button.choice", { onclick: () => { closeDialog(); use(i); } },
    h("b", {}, name), h("br", {}), h("span.muted.small", {}, hint)))), h("div.actions", {}, h("button", { onclick: closeDialog }, t("common.cancel"))));
}
function addControl(pan: Panel) {
  const all = Object.keys(TYPES) as ControlType[];
  const choice = (name: string, hint: string, add: () => string) => h("button.choice", { onclick: () => {
    store.view.control = add();
    closeDialog();
    admin.render();
  } }, h("b", {}, name), h("br", {}), h("span.muted.small", {}, hint));
  const single = (type: ControlType) => choice(TYPES[type], TYPE_HINTS[type], () => { const c = newControl(type, pan); pan.controls.push(c); return c.id; });
  dialog(t("panel.add_control"), h("div.choices", {}, h("h3", {}, t("panel.can_operate")), all.filter((type) => !READ_ONLY.includes(type)).map(single),
    h("h3", {}, t("panel.read_only")), READ_ONLY.map(single),
    h("h3", {}, t("panel.control_groups")), (Object.keys(GROUPS) as GroupKind[]).map((kind) => choice(GROUPS[kind].name, GROUPS[kind].hint, () => {
      const group = addGroup(pan, kind);
      return pan.controls.find((c) => c.group === group.id)!.id;
    }))), h("div.actions", {}, h("button", { onclick: closeDialog }, t("common.cancel"))));
}
/** Without the group: in another place, it can be changed as a whole */
const single = ({ group: _, ...c }: Control) => c as Control;
function properties() {
  const c = control(), pan = panel();
  if (!c || !pan) return h("p.muted", {}, t("panel.nothing_selected"));
  const group = groupOf(pan, c);
  const remove = () => {
    pan.controls.splice(pan.controls.indexOf(c), 1);
    dropEmptyGroups(pan);
    store.view.control = pan.controls[0]?.id;
  };
  const out = controlProperties(c, pan, group);
  if (c.type !== "button" && c.type !== "plus_minus") {
    out.splice(2, 0, selectField(t("control.show"), showState(c) ? "state" : "name", [["name", t("common.name")], ["state", t("control.state")]], (value) => { c.show = value; admin.render(); }));
  }

  out.push(h("h3", {}, t("control.layout")), selectField(t("control.position"), c.layout.type, [["border", t("control.border")], ["center", t("control.center")]], (type) => { c.layout.type = type; admin.render(); }));
  if (c.layout.type === "border") {
    out.push(numberField(t("control.angle"), c.layout, "angle", { min: 0, max: 360, step: 5 }, "layout-angle"),
      numberField(t("control.width"), c.layout, "width", { min: 10, max: 300, step: 5 }, "layout-width"));
  }
  out.push(h("h3", {}, t("theme.title")), hueField(t("theme.color"), c, t("theme.same_as_page")),
    h("div.actions", {}, h("button", { onclick: () => { store.clipboard = structuredClone(single(c)); admin.render(); } }, t("common.copy")),
      h("button", { onclick: () => { store.clipboard = structuredClone(single(c)); remove(); admin.render(); } }, t("common.cut")),
      h("button.danger", { onclick: () => confirmDelete(titleOf(c), remove) }, t("common.delete"))));
  return out;
}

/** `optional`: choosing it again takes the icon away */
export function iconPicker(object: { icon: string }, optional = true, icons = ICONS) {
  const button = (name: string) => h("button", { type: "button", title: name, "aria-label": name, "aria-pressed": String(object.icon === name),
    onclick: () => { object.icon = optional && object.icon === name ? "" : name; admin.render(); } }, svg("svg", { viewBox: "0 0 24 24" }, svg("path", { d: icons[name] })));
  return h("div.icons", { role: "group", "aria-label": t("common.icon") }, Object.keys(icons).map(button));
}
/** Info and Control: what a control also has without a place on a panel */
export function controlProperties(c: Control, pan?: Panel, group?: Group): Children[] {
  return [h("h3", {}, t("control.info")), textField(t("common.name"), c, "name", { placeholder: "entity" in c ? t("control.name_from_ha") : "", maxLength: 40 }), iconPicker(c),
    h("h3", {}, "Control"), pan && group && groupFields(pan, group), field(t("control.type"), h("input", { type: "text", value: TYPES[c.type] || c.type, disabled: true })),
    !group && controlFields(c)];
}

/** The entity belongs to the group. The rest of its controls is fixed. */
function groupFields(pan: Panel, group: Group): Children[] {
  const input = h("input", { type: "text", value: group.entity, spellcheck: false, autocomplete: "off", placeholder: `${GROUPS[group.kind].domain}.bedroom`,
    oninput: (e: Event) => { setGroupEntity(pan, group, (e.target as HTMLInputElement).value.trim()); changed(); } });
  return [field(t("control.entity_of", { name: GROUPS[group.kind].name }), input),
    h("p.muted.small", {}, t("control.group_description")),
    h("button.small.danger", { onclick: () => confirmDelete(GROUPS[group.kind].name, () => {
      pan.controls = pan.controls.filter((c) => c.group !== group.id);
      dropEmptyGroups(pan);
      store.view.control = pan.controls[0]?.id;
    }) }, t("panel.delete_group"))];
}
/** The settings that only this type of control has */
function controlFields(c: Control): Children[] {
  const out: Children[] = [];
  if (c.type === "slider") {
    out.push(
      selectField(t("control.property"), c.property, (Object.keys(PROPERTIES) as Property[]).map((key) => [key, PROPERTIES[key][0]]), (key) => {
        const [, , min, max, step, unit] = PROPERTIES[key];
        Object.assign(c, { property: key, min, max, step, unit });
        store.deviceErrors = [];
        admin.render();
      }),
      textField("Entity ID", c, "entity", { placeholder: PROPERTIES[c.property]?.[1][0] + ".bedroom" }),
      numberField(t("control.min"), c, "min"), numberField(t("control.max"), c, "max"), numberField(t("control.step"), c, "step", { min: 0 }),
      textField(t("control.unit"), c, "unit", { maxLength: 6 }));
  } else if (c.type === "button") out.push(...actionFields(t("control.action.press"), c.action, true));
  else if (c.type === "plus_minus") out.push(...actionFields(t("control.action.left"), c.down), ...actionFields(t("control.action.right"), c.up));
  else {
    if (c.type === "select") {
      out.push(selectField(t("control.property"), c.source ?? "option", (Object.keys(SOURCES) as Source[]).map((key) => [key, SOURCES[key][0]]),
        (key) => { c.source = key; store.deviceErrors = []; admin.render(); }));
    }
    out.push(textField("Entity ID", c, "entity", { placeholder: domainsOf(c)[0] + ".bedroom" }));
    if (c.type === "text_select") {
      out.push(field(t("control.options"), h("textarea", { rows: 4, value: c.options.join("\n"), oninput: (e: Event) => {
        c.options = (e.target as HTMLTextAreaElement).value.split("\n").map((line) => line.trim()).filter(Boolean);
        changed();
      } })));
    }
    if (c.type === "sensor") {
      out.push(textField(t("control.attribute"), c as { attribute: string }, "attribute", { maxLength: 60, placeholder: t("control.attribute_empty") }),
        textField(t("control.unit"), c as { unit: string }, "unit", { maxLength: 8, placeholder: t("control.unit_from_ha") }),
        selectField(t("control.decimals"), String(c.decimals ?? ""), [["", t("control.decimals_from_ha")], ["0", "0"], ["1", "1"], ["2", "2"], ["3", "3"]],
          (value) => { c.decimals = value === "" ? null : Number(value); changed(); }));
    }
    if (c.type === "event") out.push(h("p.muted.small", {}, t("control.event_description")));
  }
  if ("immediate" in c) {
    out.push(h("label.check", {}, h("input", { type: "checkbox", checked: c.immediate, onchange: (e: Event) => { c.immediate = (e.target as HTMLInputElement).checked; changed(); } }),
      t("control.immediate")));
  }
  if (c.type === "button" || c.type === "plus_minus") out.push(h("p.muted.small", {}, t("control.action.data_description")));

  return out;
}
