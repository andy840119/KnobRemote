/** The language of the texts on the device. The page only has Traditional Chinese for now. */
export type Language = "zh-TW" | "zh-CN" | "en";

/** Marks a text of the page, so that it can be translated. t`… ${value} …` is for a text with values. */
export function t(text: string | TemplateStringsArray, ...values: unknown[]): string {
  return typeof text === "string" ? text : String.raw({ raw: text }, ...values);
}
