// Small helpers to make and update elements

type Child = Node | string | null | undefined | false;
export type Children = Child | Children[];
type Props = Record<string, unknown>;
type Attributes = Record<string, string | number | undefined>;

/** Like $(), for an element that is only there sometimes */
export const find = <T extends HTMLElement = HTMLElement>(id: string) => document.getElementById(id) as T | null;

export function $<T extends HTMLElement = HTMLElement>(id: string): T {
  const el = document.getElementById(id);
  if (!el) throw new Error(`No element with the id ${id}`);
  return el as T;
}

const isShown = (child: Child): child is Node | string => child !== null && child !== undefined && child !== false;

/** An HTML element. `spec` is the tag and its classes, such as "p.muted.small". */
export function h(spec: string, props: Props, ...children: Children[]): HTMLElement {
  const [tag, ...classes] = spec.split(".");
  const el = document.createElement(tag);
  if (classes.length) el.className = classes.join(" ");
  for (const [key, value] of Object.entries(props)) {
    if (value === undefined || value === false) continue;
    if (key in el && !key.startsWith("aria")) (el as unknown as Props)[key] = value;
    else el.setAttribute(key, value === true ? "" : String(value));
  }
  el.append(...((children as unknown[]).flat(Infinity) as Child[]).filter(isShown));
  return el;
}

export function svg(tag: string, props: Attributes, ...children: Child[]): SVGElement {
  const el = document.createElementNS("http://www.w3.org/2000/svg", tag);
  for (const [key, value] of Object.entries(props)) if (value !== undefined) el.setAttribute(key, String(value));
  el.append(...children.filter(isShown));
  return el;
}

export const tableRow = (cells: (string | number)[]) => h("tr", {}, cells.map((cell) => h("td", {}, String(cell))));

/** Buttons are made once and then only updated, or one could be replaced between pressing and releasing it */
export function choices<K extends string>(id: string, names: Partial<Record<K, string>>, chosen: K | K[] | null | undefined, choose: (key: K) => void, role?: string) {
  const box = $(id), keys = Object.keys(names) as K[];
  if (box.dataset.shown !== keys.join()) {
    box.dataset.shown = keys.join();
    box.replaceChildren(...keys.map((key) => h("button", { "data-key": key, role, onclick: () => choose(key) }, names[key])));
  }
  const all: unknown[] = Array.isArray(chosen) ? chosen : [chosen];
  for (const button of box.querySelectorAll("button"))
    button.setAttribute(role ? "aria-selected" : "aria-pressed", String(all.includes(button.dataset.key)));
}

export function saveFile(name: string, content: Blob) {
  const url = URL.createObjectURL(content);
  h("a", { href: url, download: name }).click();
  URL.revokeObjectURL(url);
}

/** Runs it after this time. While the page is in the background it waits, and runs as soon as someone sees the page again. */
export function laterWhenSeen(run: () => void, ms: number) {
  setTimeout(() => {
    if (document.hidden) document.addEventListener("visibilitychange", run, { once: true });
    else run();
  }, ms);
}
