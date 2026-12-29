// One page: its panels and controls, and its info card
import { h, svg, type Children } from "../common/dom";
import { controlError, ERRORS, overlapping } from "./checks";
import { actionFields, changed, field, hueField, numberField, selectField, textField } from "./fields";
import { ICONS } from "./icons";
import { closeDialog, confirmDelete, dialog, grip, rename, sortable } from "./lists";
import type { ControlType, Panel, Property } from "./model";
import { controlsOf, newControl, newId, newPanel, PROPERTIES, TYPE_HINTS, TYPES } from "./model";
import { showState, titleOf } from "./preview";
import { admin, control, page, panel, store } from "./store";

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
      open && h("button.small", { onclick: () => rename(pan, "重新命名 panel") }, "改名"),
      open && h("button.small.danger", { onclick: () => confirmDelete(pan.name, () => { p.panels.splice(p.panels.indexOf(pan), 1); store.view.panel = p.panels[0]?.id; store.view.control = null; }) }, "刪除"),
      !open && h("span.muted", {}, "›")), p.panels, pan, grip()));
    if (!open) continue;
    out.push(h("div.panel-items", {}, pan.controls.map((c, i) => {
      const error = controlError(c);
      return sortable(
      h("div.row.item" + (c.id === store.view.control ? ".selected" : ""), {}, h("span.number", {}, String(i + 1)),
        h("button.name", { onclick: () => { store.view.control = c.id; admin.render(); } }, titleOf(c)),
        error ? h("span.bad", { title: ERRORS[error] ?? error }, "!") : problems.has(c.id) && h("span.warned", { title: "位置重疊" }, "!")),
      pan.controls, c, grip());
    }),
      h("button", { onclick: () => addControl(pan) }, "+ 新增 control")));
  }
  out.push(h("button", { onclick: () => { const pan = newPanel(p); p.panels.push(pan); store.view.panel = pan.id; store.view.control = null; admin.render(); } }, "+ 新增 panel"));
  return out;
}
function addControl(pan: Panel) {
  dialog("新增 control", (Object.entries(TYPES) as [ControlType, string][]).map(([type, name]) => h("button.choice", { onclick: () => {
    const c = newControl(type, pan);
    pan.controls.push(c);
    store.view.control = c.id;
    closeDialog();
    admin.render();
  } }, h("b", {}, name), h("br", {}), h("span.muted.small", {}, TYPE_HINTS[type]))), h("div.actions", {}, h("button", { onclick: closeDialog }, "取消")));
}
function properties() {
  const c = control(), pan = panel();
  if (!c || !pan) return h("p.muted", {}, "從左邊或預覽選一個 control。");
  const iconButton = (name: string) => h("button", { type: "button", title: name, "aria-label": name, "aria-pressed": String(c.icon === name),
    onclick: () => { c.icon = name; admin.render(); } }, svg("svg", { viewBox: "0 0 24 24" }, svg("path", { d: ICONS[name] })));
  const out: Children[] = [h("h3", {}, "Info"), textField("名稱", c, "name", { placeholder: "entity" in c ? "使用 HA 的名稱" : "", maxLength: 40 }),
    h("div.icons", { role: "group", "aria-label": "圖示" }, Object.keys(ICONS).map(iconButton)),
    h("h3", {}, "Control"), field("元件", h("input", { type: "text", value: TYPES[c.type] || c.type, disabled: true }))];
  if (c.type === "slider" || c.type === "switch") {
    out.splice(2, 0, selectField("在 panel 顯示", showState(c) ? "state" : "name", [["name", "名稱"], ["state", "狀態"]], (value) => { c.show = value; admin.render(); }));
  }
  if (c.type === "slider") {
    out.push(
      selectField("調整項目", c.property, (Object.keys(PROPERTIES) as Property[]).map((key) => [key, PROPERTIES[key][0]]), (key) => {
        const [, , min, max, step, unit] = PROPERTIES[key];
        Object.assign(c, { property: key, min, max, step, unit });
        store.deviceErrors = [];
        admin.render();
      }),
      textField("Entity ID", c, "entity", { placeholder: PROPERTIES[c.property]?.[1][0] + ".bedroom" }),
      numberField("最小值", c, "min"), numberField("最大值", c, "max"), numberField("每格變化", c, "step", { min: 0 }),
      textField("單位", c, "unit", { maxLength: 6 }),
      h("label.check", {}, h("input", { type: "checkbox", checked: c.immediate, onchange: (e: Event) => { c.immediate = (e.target as HTMLInputElement).checked; changed(); } }),
        "Immediately-Apply（轉動時立即送出）"));
  } else if (c.type === "switch") out.push(textField("Entity ID", c, "entity", { placeholder: "light.bedroom" }));
  else if (c.type === "button") out.push(...actionFields("按下時", c.action, true));
  else if (c.type === "plus_minus") out.push(...actionFields("往左轉一格（減）", c.down), ...actionFields("往右轉一格（增）", c.up));
  if (c.type === "button" || c.type === "plus_minus") out.push(h("p.muted.small", {}, "參數寫成「名稱: 數值」，多個用分號隔開。"));

  out.push(h("h3", {}, "Layout"), selectField("Type", c.layout.type, [["border", "border（外圈）"], ["center", "center（中心）"]], (type) => { c.layout.type = type; admin.render(); }));
  if (c.layout.type === "border") {
    out.push(numberField("角度", c.layout, "angle", { min: 0, max: 360, step: 5 }, "layout-angle"),
      numberField("寬度", c.layout, "width", { min: 10, max: 300, step: 5 }, "layout-width"));
  }
  out.push(h("h3", {}, "Theme"), hueField("配色", c, "跟隨 page"),
    h("div.actions", {}, h("button", { onclick: () => {
      const copy = { ...structuredClone(c), id: newId("c") };
      pan.controls.splice(pan.controls.indexOf(c) + 1, 0, copy);
      store.view.control = copy.id;
      admin.render();
    } }, "複製"), h("button.danger", { onclick: () => confirmDelete(titleOf(c), () => { pan.controls.splice(pan.controls.indexOf(c), 1); store.view.control = pan.controls[0]?.id; }) }, "刪除")));
  return out;
}

export function infoView() {
  const p = page()!, options = controlsOf(p);
  return h("div.columns", {},
    h("div.card", {}, h("h2", {}, "Control"), h("p.muted.small", {}, "在 Home 按住螢幕並轉旋鈕，就能操作這個 control。"),
      selectField("選擇", p.info_control ?? "", [["", "第一個 panel 的主要 control"], ...options.map((c): [string, string] => [c.id, titleOf(c)])],
        (id) => { p.info_control = id || null; admin.render(); })),
    h("div.middle", {}, h("div", { id: "preview" }), h("div", { id: "notes" })),
    h("div.card", {}, h("p.muted.small", {}, "這個原型的 info card 內容是固定的：圖示、page 名稱、數值和 control 名稱。自由編輯位置和文字大小之後再做。")));
}
