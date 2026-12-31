// Form fields. They change the settings while typing, and only the preview, list and footer are drawn again.
import { t } from "../common/i18n";
import { h, type Children } from "../common/dom";
import type { Action, Hue } from "./model";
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
export function hueField(label: string, object: { hue: Hue }, inherit?: string): Children[] {
  type Mode = "inherit" | "none" | "hue";
  const mode: Mode = object.hue === null || object.hue === undefined ? "inherit" : object.hue < 0 ? "none" : "hue";
  return [
    selectField<Mode>(label, mode, [...(inherit ? [["inherit", inherit] as [Mode, string]] : []), ["hue", t("common.choose_color")], ["none", t("common.no_color")]], (next) => {
      object.hue = { inherit: null, none: -1, hue: 45 }[next];
      store.deviceErrors = [];
      admin.render();
    }),
    mode === "hue" && h("input.hue", { type: "range", min: 0, max: 360, value: object.hue, "aria-label": t("common.hue"),
      oninput: (e: Event) => { object.hue = Number(valueOf(e)); changed(); } }),
  ];
}
export function actionFields(title: string, action: Action, onlyOne = false): Children[] {
  const data = h("input", { type: "text", value: Object.entries(action.data || {}).map(([k, v]) => `${k}: ${v}`).join("; "), placeholder: t("control.action.optional"),
    spellcheck: false, oninput: (e: Event) => {
      action.data = Object.fromEntries(valueOf(e).split(";").map((part) => part.split(/:(.*)/s).slice(0, 2).map((s) => s.trim())).filter(([k, v]) => k && v));
      changed();
    } });
  return [
    h("h3", {}, title),
    textField("Entity ID", action, "entity", { placeholder: onlyOne ? "script.movie_mode" : "remote.bedroom" }),
    textField("HA action", action, "name", { placeholder: onlyOne ? t("control.action.name_optional") : "remote.send_command" }),
    field(t("control.action.data"), data),
  ];
}
