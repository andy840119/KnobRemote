// Form fields. They change the settings while typing, and only the preview, list and footer are drawn again.
import { h } from "../common/dom";
import { admin, store } from "./store";

type Props = Record<string, unknown>;
/** The keys of T with a value of the type V */
type KeysOf<T, V> = { [K in keyof T]-?: T[K] extends V ? K : never }[keyof T];
const valueOf = (e: Event) => (e.target as HTMLInputElement | HTMLSelectElement).value;

export function changed() { store.deviceErrors = []; admin.refresh(); }
export function field(label: string, input: HTMLElement, id?: string) { if (id) input.id = id; return h("label.field", {}, h("span.muted", {}, label), input); }
export function textField<T>(label: string, object: T, key: KeysOf<T, string>, props: Props = {}) {
  return field(label, h("input", { type: "text", value: object[key] ?? "", spellcheck: false, autocomplete: "off", ...props,
    oninput: (e: Event) => { (object[key] as string) = valueOf(e).trim(); changed(); } }));
}
export function numberField<T>(label: string, object: T, key: KeysOf<T, number>, props: Props = {}, id?: string) {
  return field(label, h("input", { type: "number", value: object[key], step: "any", ...props,
    oninput: (e: Event) => {
      const input = e.target as HTMLInputElement;
      if (input.value !== "" && input.validity.valid) { (object[key] as number) = Number(input.value); changed(); }
    } }), id);
}
export function selectField<K extends string>(label: string, value: K, options: [K, string][], onchange: (key: K) => void) {
  return field(label, h("select", { onchange: (e: Event) => onchange(valueOf(e) as K) },
    options.map(([key, name]) => h("option", { value: key, selected: key === value }, name))));
}
