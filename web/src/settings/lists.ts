// Lists that can be ordered, and dialogs
import { t } from "../common/i18n";
import { $, h, type Children } from "../common/dom";
import { admin } from "./store";

interface Item { id: string }
let moving: { list: Item[]; item: Item } | null = null;

/** Lets the user move the row, and `item` in `list` with it. `sorted` is called after that. */
export function sortable<T extends Item>(row: HTMLElement, list: T[], item: T, handle: HTMLElement, sorted: (list: T[]) => void = () => {}) {
  handle.draggable = true;
  handle.addEventListener("dragstart", (e) => {
    moving = { list, item };
    e.dataTransfer!.setDragImage(row, 10, 10);
    e.dataTransfer!.effectAllowed = "move";
  });
  handle.addEventListener("dragend", () => { moving = null; });
  row.addEventListener("dragover", (e) => { if (moving?.list === list) { e.preventDefault(); row.classList.add("over"); } });
  row.addEventListener("dragleave", () => row.classList.remove("over"));
  row.addEventListener("drop", (e) => {
    if (moving?.list !== list) return;
    e.preventDefault();
    const target = list.indexOf(item);
    list.splice(target, 0, ...list.splice(list.indexOf(moving.item as T), 1));
    moving = null;
    sorted(list);
    admin.render();
  });
  // Drag does not exist on a keyboard, and hardly on a phone
  handle.tabIndex = 0;
  handle.setAttribute("role", "button");
  handle.title = t("common.drag_to_sort");
  handle.addEventListener("keydown", (e) => {
    const step = e.key === "ArrowUp" ? -1 : e.key === "ArrowDown" ? 1 : 0, from = list.indexOf(item);
    if (!step || !list[from + step]) return;
    e.preventDefault();
    list.splice(from + step, 0, ...list.splice(from, 1));
    sorted(list);
    admin.render();
    document.querySelector<HTMLElement>(`[data-handle="${item.id}"]`)?.focus();
  });
  handle.dataset.handle = item.id;
  row.prepend(handle);
  return row;
}
export const grip = () => h("span.handle", { "aria-label": t("common.sort") }, "☰");

const box = () => $<HTMLDialogElement>("dialog");
export function dialog(title: string, ...content: Children[]) {
  box().replaceChildren(h("h2", {}, title), h("div", {}, content));
  box().showModal();
}
export const closeDialog = () => box().close();
export function confirmDelete(name: string, action: () => void) {
  dialog(t("common.confirm_delete", { name }), h("p.muted", {}, t("common.not_applied_yet")),
    h("div.actions", {}, h("button", { onclick: closeDialog }, t("common.cancel")),
      h("button.danger", { onclick: () => { closeDialog(); action(); admin.render(); } }, t("common.delete"))));
}
export function rename(object: { name: string }, title: string) {
  const input = h("input", { type: "text", value: object.name, maxLength: 40 }) as HTMLInputElement;
  const form = h("form", { onsubmit: (e: Event) => { e.preventDefault(); if (input.value.trim()) object.name = input.value.trim(); closeDialog(); admin.render(); } },
    input, h("div.actions", {}, h("button", { type: "button", onclick: closeDialog }, t("common.cancel")), h("button.primary", {}, t("common.ok"))));
  dialog(title, form);
  input.select();
}
