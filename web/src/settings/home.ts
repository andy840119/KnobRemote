// The list of pages
import { t } from "../common/i18n";
import { h } from "../common/dom";
import { controlError, itemError } from "./checks";
import { confirmDelete, grip, rename, sortable } from "./lists";
import type { Control, Page, Panel } from "./model";
import { controlsOf, newId } from "./model";
import { chooseTemplate } from "./page";
import { admin, store } from "./store";
import { panelFromTemplate } from "./templates";

export function homeView() {
  const rows = store.config.pages.map((p) => sortable(
    h("div.row", {}, h("span.name", {}, p.name),
      (!p.panels.length || controlsOf(p).some(controlError) || p.info_items?.some(itemError)) && h("span.bad", { title: t("有需要修正的地方") }, "!"),
      h("button.small", { onclick: () => rename(p, t("重新命名 page")) }, t("重新命名")),
      h("button.small.danger", { onclick: () => confirmDelete(p.name, () => store.config.pages.splice(store.config.pages.indexOf(p), 1)) }, t("刪除")),
      h("button", { onclick: () => openPage(p) }, t("編輯 ›"))), store.config.pages, p, grip()));
  return h("div.narrow", {}, h("h2", {}, "Page"),
    h("p.muted.small", {}, t("一個 page 通常是一個電器。順序就是在裝置上轉旋鈕切換的順序。")),
    rows, h("button", { disabled: store.config.pages.length >= 20, onclick: addPage }, store.config.pages.length >= 20 ? t("最多 20 個 page") : t("+ 新增 page")));
}
function addPage() {
  chooseTemplate(t("新增 page"), (index) => {
    const p: Page = { id: newId("p"), name: `Page ${store.config.pages.length + 1}`, hue: null, info_control: null, panels: [panelFromTemplate(index, "Panel 1")] };
    store.config.pages.push(p);
    openPage(p);
    rename(p, t("新的 page 叫什麼？"));
  });
}
export function openPage(p: Page, pan?: Panel, c?: Control, item?: string) {
  store.view = { tab: "page", page: p.id, pageTab: item ? "info" : "panels", item, panel: (pan || p.panels[0])?.id, control: (c || pan?.controls[0] || p.panels[0]?.controls[0])?.id };
  admin.render();
}
