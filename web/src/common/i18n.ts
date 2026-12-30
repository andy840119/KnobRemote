/*
 * The language of the page. It is the one of the device (設定 > System), so the
 * page only learns it with the settings. It is kept in the browser: when it
 * turns out to be another one, the page is loaded again, because many texts are
 * made only once.
 *
 * The sources have the texts in Traditional Chinese. t("…") gives them in the
 * language of the page, and t`… ${value} …` does it for a text with values: in
 * english.ts it is found as "… {} …". Names that the user gave are never
 * translated.
 */
import { ENGLISH } from "./english";
import { toSimplified } from "./simplified";

export type Language = "zh-TW" | "zh-CN" | "en";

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

function translate(text: string): string {
  if (language === "en") return ENGLISH[text] ?? text;
  if (language === "zh-CN") return toSimplified(text);
  return text;
}

export function t(text: string | TemplateStringsArray, ...values: unknown[]): string {
  if (typeof text === "string") return translate(text);
  const parts = translate(text.join("{}")).split("{}");
  return parts.map((part, i) => part + (i < values.length ? String(values[i]) : "")).join("");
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

/* The texts that are written in index.html. */
export function translatePage(): void {
  document.documentElement.lang = language === "zh-TW" ? "zh-Hant" : language === "zh-CN" ? "zh-Hans" : "en";
  if (language === "zh-TW") return;

  const nodes = document.createTreeWalker(document.body, NodeFilter.SHOW_TEXT);
  while (nodes.nextNode()) {
    const node = nodes.currentNode as Text;
    const text = node.data.trim();
    if (text !== "" && node.parentElement?.closest("script, style") === null)
      node.data = node.data.replace(text, () => translate(text));
  }
  for (const element of document.querySelectorAll("[title], [aria-label], [placeholder]"))
    for (const name of ["title", "aria-label", "placeholder"]) {
      const text = element.getAttribute(name);
      if (text !== null) element.setAttribute(name, translate(text));
    }
}
