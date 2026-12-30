/*
 * The language of the page. It is the one of the device (System > name and
 * language), so the page only learns it with the settings. It is kept in the
 * browser: when it turns out to be another one, the page is loaded again,
 * because many texts are made only once.
 *
 * The texts are in src/locales, one file for each language, all with the same
 * keys. t("shade.title") gives one, and t("…", { count: 3 }) fills in {count}.
 * In index.html, data-i18n="key" is the text of an element, and
 * data-i18n-aria-label="key" its label. Names that the user gave are never
 * translated.
 */
import en from "../locales/en.json";
import zhCN from "../locales/zh-CN.json";
import zhTW from "../locales/zh-TW.json";

export type Language = "zh-TW" | "zh-CN" | "en";
type Texts = typeof zhTW;
type KeysOf<T> = { [K in keyof T & string]: T[K] extends string ? K : `${K}.${KeysOf<T[K]>}` }[keyof T & string];
export type TextKey = KeysOf<Texts>;

const TEXTS: Record<Language, Texts> = { "zh-TW": zhTW, "zh-CN": zhCN, en };
const KEY = "knob-language";

function kept(): Language {
  try {
    const value = localStorage.getItem(KEY);
    if (value === "zh-CN" || value === "en") return value;
  } catch {
    // The browser does not let the page keep anything.
  }
  return "zh-TW";
}

export const language: Language = kept();

export function t(key: TextKey, values: Record<string, unknown> = {}): string {
  let text: unknown = TEXTS[language];
  for (const part of key.split(".")) text = (text as Record<string, unknown>)[part];
  return (text as string).replace(/\{(\w+)\}/g, (_, name: string) => String(values[name]));
}

/* Loads the page again if the device has another language. Returns whether it does. */
export function useLanguage(wanted: Language): boolean {
  if (wanted === language) return false;
  try {
    localStorage.setItem(KEY, wanted);
  } catch {
    return false;
  }
  // Without this check, a browser that forgets it would load the page forever.
  if (kept() !== wanted) return false;
  location.reload();
  return true;
}

/* Puts the texts into index.html. */
export function translatePage(): void {
  document.documentElement.lang = language === "zh-TW" ? "zh-Hant" : language === "zh-CN" ? "zh-Hans" : "en";
  for (const element of document.querySelectorAll<HTMLElement>("[data-i18n]"))
    element.textContent = t(element.dataset.i18n as TextKey);
  for (const element of document.querySelectorAll<HTMLElement>("[data-i18n-aria-label]"))
    element.setAttribute("aria-label", t(element.dataset.i18nAriaLabel as TextKey));
}
