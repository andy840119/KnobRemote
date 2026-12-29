// One page: its panels and controls, and its info card
import { h, svg, type Children } from "../common/dom";
import { controlError, ERRORS, overlapping } from "./checks";
import { actionFields, changed, field, hueField, numberField, selectField, textField } from "./fields";
import { ICONS } from "./icons";
import { closeDialog, confirmDelete, dialog, grip, rename, sortable } from "./lists";
import type { Control, ControlType, Group, GroupKind, Panel, Property, Source } from "./model";
import { controlsOf, copyControl, copyPanel, domainsOf, dropEmptyGroups, groupOf, isReadOnly, newControl, newPanel, PROPERTIES, READ_ONLY, SOURCES, TYPE_HINTS, TYPES, unitsOf } from "./model";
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
        error ? h("span.bad", { title: ERRORS[error] ?? error }, "!") : problems.has(c.id) && h("span.warned", { title: "位置重疊" }, "!")),
      list, item, grip(), sort);
    };
    out.push(h("div.panel-items", {}, h("div.actions-left", {},
        h("button.small", { onclick: () => rename(pan, "重新命名 panel") }, "改名"),
        h("button.small", { onclick: () => {
        const copy = { ...copyPanel(pan), name: `${pan.name} 複製` };
        p.panels.splice(p.panels.indexOf(pan) + 1, 0, copy);
        openPanel(copy);
      } }, "複製"),
        h("button.small.danger", { onclick: () => confirmDelete(pan.name, () => { p.panels.splice(p.panels.indexOf(pan), 1); store.view.panel = p.panels[0]?.id; store.view.control = null; }) }, "刪除")),
      units.map((unit) => unit.group
      ? sortable(h("div.group", {}, h("span.group-name", {}, GROUPS[unit.group.kind].name), h("div.group-items", {}, unit.controls.map((c) => row(c, unit.controls, c)))),
        units, unit, grip(), sort)
      : row(unit.controls[0], units, unit)),
      h("div.actions-left", {}, h("button", { onclick: () => addControl(pan) }, "+ 新增 control"),
        store.clipboard && h("button", { onclick: () => {
          const c = copyControl(store.clipboard!);
          pan.controls.push(c);
          store.view.control = c.id;
          admin.render();
        } }, `貼上「${titleOf(store.clipboard)}」`))));
  }
  out.push(h("button", { onclick: () => chooseTemplate("新增 panel", (index) => {
    const pan = panelFromTemplate(index, newPanel(p).name);
    p.panels.push(pan);
    openPanel(pan);
  }) }, "+ 新增 panel"));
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
    h("b", {}, name), h("br", {}), h("span.muted.small", {}, hint)))), h("div.actions", {}, h("button", { onclick: closeDialog }, "取消")));
}
function addControl(pan: Panel) {
  const all = Object.keys(TYPES) as ControlType[];
  const choice = (name: string, hint: string, add: () => string) => h("button.choice", { onclick: () => {
    store.view.control = add();
    closeDialog();
    admin.render();
  } }, h("b", {}, name), h("br", {}), h("span.muted.small", {}, hint));
  const single = (type: ControlType) => choice(TYPES[type], TYPE_HINTS[type], () => { const c = newControl(type, pan); pan.controls.push(c); return c.id; });
  dialog("新增 control", h("div.choices", {}, h("h3", {}, "可以操作"), all.filter((type) => !READ_ONLY.includes(type)).map(single),
    h("h3", {}, "只能看"), READ_ONLY.map(single),
    h("h3", {}, "一組 control，用在同一個家電"), (Object.keys(GROUPS) as GroupKind[]).map((kind) => choice(GROUPS[kind].name, GROUPS[kind].hint, () => {
      const group = addGroup(pan, kind);
      return pan.controls.find((c) => c.group === group.id)!.id;
    }))), h("div.actions", {}, h("button", { onclick: closeDialog }, "取消")));
}
/** Without the group: in another place, it can be changed as a whole */
const single = ({ group: _, ...c }: Control) => c as Control;
function properties() {
  const c = control(), pan = panel();
  if (!c || !pan) return h("p.muted", {}, "從左邊或預覽選一個 control。");
  const group = groupOf(pan, c);
  const remove = () => {
    pan.controls.splice(pan.controls.indexOf(c), 1);
    dropEmptyGroups(pan);
    store.view.control = pan.controls[0]?.id;
  };
  const iconButton = (name: string) => h("button", { type: "button", title: name, "aria-label": name, "aria-pressed": String(c.icon === name),
    onclick: () => { c.icon = c.icon === name ? "" : name; admin.render(); } }, svg("svg", { viewBox: "0 0 24 24" }, svg("path", { d: ICONS[name] })));
  const out: Children[] = [h("h3", {}, "Info"), textField("名稱", c, "name", { placeholder: "entity" in c ? "使用 HA 的名稱" : "", maxLength: 40 }),
    h("div.icons", { role: "group", "aria-label": "圖示" }, Object.keys(ICONS).map(iconButton)),
    h("h3", {}, "Control"), group && groupFields(pan, group), field("元件", h("input", { type: "text", value: TYPES[c.type] || c.type, disabled: true }))];
  if (c.type !== "button" && c.type !== "plus_minus") {
    out.splice(2, 0, selectField("在 panel 顯示", showState(c) ? "state" : "name", [["name", "名稱"], ["state", "狀態"]], (value) => { c.show = value; admin.render(); }));
  }
  if (!group) out.push(...controlFields(c));

  out.push(h("h3", {}, "Layout"), selectField("Type", c.layout.type, [["border", "border（外圈）"], ["center", "center（中心）"]], (type) => { c.layout.type = type; admin.render(); }));
  if (c.layout.type === "border") {
    out.push(numberField("角度", c.layout, "angle", { min: 0, max: 360, step: 5 }, "layout-angle"),
      numberField("寬度", c.layout, "width", { min: 10, max: 300, step: 5 }, "layout-width"));
  }
  out.push(h("h3", {}, "Theme"), hueField("配色", c, "跟隨 page"),
    h("div.actions", {}, h("button", { onclick: () => { store.clipboard = structuredClone(single(c)); admin.render(); } }, "複製"),
      h("button", { onclick: () => { store.clipboard = structuredClone(single(c)); remove(); admin.render(); } }, "剪下"),
      h("button.danger", { onclick: () => confirmDelete(titleOf(c), remove) }, "刪除")));
  return out;
}

/** The entity belongs to the group. The rest of its controls is fixed. */
function groupFields(pan: Panel, group: Group): Children[] {
  const input = h("input", { type: "text", value: group.entity, spellcheck: false, autocomplete: "off", placeholder: `${GROUPS[group.kind].domain}.bedroom`,
    oninput: (e: Event) => { setGroupEntity(pan, group, (e.target as HTMLInputElement).value.trim()); changed(); } });
  return [field(`${GROUPS[group.kind].name} 的 Entity ID`, input),
    h("p.muted.small", {}, "這一組的 control 共用這個 entity，元件和它的設定是固定的。"),
    h("button.small.danger", { onclick: () => confirmDelete(GROUPS[group.kind].name, () => {
      pan.controls = pan.controls.filter((c) => c.group !== group.id);
      dropEmptyGroups(pan);
      store.view.control = pan.controls[0]?.id;
    }) }, "刪除整組")];
}
/** The settings that only this type of control has */
function controlFields(c: Control): Children[] {
  const out: Children[] = [];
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
      textField("單位", c, "unit", { maxLength: 6 }));
  } else if (c.type === "button") out.push(...actionFields("按下時", c.action, true));
  else if (c.type === "plus_minus") out.push(...actionFields("往左轉一格（減）", c.down), ...actionFields("往右轉一格（增）", c.up));
  else {
    if (c.type === "select") {
      out.push(selectField("調整項目", c.source ?? "option", (Object.keys(SOURCES) as Source[]).map((key) => [key, SOURCES[key][0]]),
        (key) => { c.source = key; store.deviceErrors = []; admin.render(); }));
    }
    out.push(textField("Entity ID", c, "entity", { placeholder: domainsOf(c)[0] + ".bedroom" }));
    if (c.type === "text_select") {
      out.push(field("可以選的文字，一行一個", h("textarea", { rows: 4, value: c.options.join("\n"), oninput: (e: Event) => {
        c.options = (e.target as HTMLTextAreaElement).value.split("\n").map((line) => line.trim()).filter(Boolean);
        changed();
      } })));
    }
    if (c.type === "sensor") {
      out.push(textField("屬性", c as { attribute: string }, "attribute", { maxLength: 60, placeholder: "不填：顯示狀態" }),
        textField("單位", c as { unit: string }, "unit", { maxLength: 8, placeholder: "使用 HA 的單位" }),
        selectField("小數位數", String(c.decimals ?? ""), [["", "照 HA 傳來的"], ["0", "0"], ["1", "1"], ["2", "2"], ["3", "3"]],
          (value) => { c.decimals = value === "" ? null : Number(value); changed(); }));
    }
    if (c.type === "event") out.push(h("p.muted.small", {}, "顯示最近一次事件，和多久以前發生。"));
  }
  if ("immediate" in c) {
    out.push(h("label.check", {}, h("input", { type: "checkbox", checked: c.immediate, onchange: (e: Event) => { c.immediate = (e.target as HTMLInputElement).checked; changed(); } }),
      "Immediately-Apply（轉動時立即送出）"));
  }
  if (c.type === "button" || c.type === "plus_minus") out.push(h("p.muted.small", {}, "參數寫成「名稱: 數值」，多個用分號隔開。"));

  return out;
}

export function infoView() {
  const p = page()!, options = controlsOf(p);
  return h("div.columns", {},
    h("div.card", {}, h("h2", {}, "Control"), h("p.muted.small", {}, "在 Home 按住螢幕並轉旋鈕，就能操作這個 control。"),
      selectField("選擇", p.info_control ?? "", [["", "第一個 panel 的主要 control"], ...options.filter((c) => !isReadOnly(c)).map((c): [string, string] => [c.id, titleOf(c)])],
        (id) => { p.info_control = id || null; admin.render(); })),
    h("div.middle", {}, h("div", { id: "preview" }), h("div", { id: "notes" })),
    h("div.card", {}, h("p.muted.small", {}, "這個原型的 info card 內容是固定的：圖示、page 名稱、數值和 control 名稱。自由編輯位置和文字大小之後再做。")));
}
