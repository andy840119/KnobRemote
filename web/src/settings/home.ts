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
      (!p.panels.length || controlsOf(p).some(controlError) || p.info_items?.some(itemError)) && h("span.bad", { title: t("home.has_errors") }, "!"),
      h("button.small", { onclick: () => rename(p, t("home.rename_page")) }, t("home.rename")),
      h("button.small.danger", { onclick: () => confirmDelete(p.name, () => store.config.pages.splice(store.config.pages.indexOf(p), 1)) }, t("common.delete")),
      h("button", { onclick: () => openPage(p) }, t("home.edit"))), store.config.pages, p, grip()));
  return h("div.narrow", {}, h("h2", {}, "Page"),
    h("p.muted.small", {}, t("home.description")),
    rows, h("button", { disabled: store.config.pages.length >= 20, onclick: addPage }, store.config.pages.length >= 20 ? t("home.max_pages") : t("home.add_page_button")));
}
function addPage() {
  chooseTemplate(t("home.add_page"), (index) => {
    const p: Page = { id: newId("p"), name: `Page ${store.config.pages.length + 1}`, hue: null, info_control: null, panels: [panelFromTemplate(index, "Panel 1")] };
    store.config.pages.push(p);
    openPage(p);
    rename(p, t("home.name_page"));
  });
}
export function openPage(p: Page, pan?: Panel, c?: Control, item?: string) {
  store.view = { tab: "page", page: p.id, pageTab: item ? "info" : "panels", item, panel: (pan || p.panels[0])?.id, control: (c || pan?.controls[0] || p.panels[0]?.controls[0])?.id };
  admin.render();
}
