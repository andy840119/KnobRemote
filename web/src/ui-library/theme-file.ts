// The style as a file, to keep it or to use it on another device
import type { Theme } from "./api";
import { MIDDLE_COLORS, OVERLAY_LINES, PANEL_LINES } from "./examples";

const FORMAT = "knobremote-theme", VERSION = 1;
const OPTIONS: Record<keyof Theme, Record<string, string>> = {
  overlay_lines: OVERLAY_LINES, panel_lines: PANEL_LINES, middle: MIDDLE_COLORS,
};

export const writeTheme = (theme: Theme) => JSON.stringify({ format: FORMAT, version: VERSION, theme }, null, 2) + "\n";

/** The content, or why it cannot be used. A setting that is not in the file stays as it is. */
export function readTheme(text: string): Partial<Theme> | string {
  let file;
  try {
    file = JSON.parse(text);
  } catch {
    return "這不是 JSON 檔案";
  }
  if (file?.format !== FORMAT || typeof file.theme !== "object" || !file.theme) return "這不是樣式設定的檔案";
  if (file.version !== VERSION) return "檔案的版本不支援";
  const theme: Record<string, string> = {};
  for (const [key, names] of Object.entries(OPTIONS)) {
    const value = file.theme[key];
    if (value === undefined) continue;
    if (typeof value !== "string" || !Object.hasOwn(names, value)) return `不認得 ${key} 的值`;
    theme[key] = value;
  }
  return Object.keys(theme).length ? theme : "檔案裡沒有設定";
}
