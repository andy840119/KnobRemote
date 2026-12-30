/*
 * The characters that the fonts of the device have, by the same rule as
 * dev/build_glyphs.py: level 1 of Big5 and of GB 2312.
 */
import type { Config } from "./model";

const OTHERS = "，。、：；！？（）「」～°—…²³µ·";

function level1(encoding: string, rows: [number, number], columns: [number, number][], last = 0xffff): string {
  const bytes: number[] = [];
  for (let row = rows[0]; row <= rows[1]; row++)
    for (const [from, to] of columns)
      for (let column = from; column <= to; column++) if ((row << 8 | column) <= last) bytes.push(row, column);
  return new TextDecoder(encoding).decode(new Uint8Array(bytes));
}

let known: Set<string> | undefined;

/** The characters of a text that the device cannot show */
export function missingGlyphs(text: string): string[] {
  known ??= new Set(level1("big5", [0xa4, 0xc6], [[0x40, 0x7e], [0xa1, 0xfe]], 0xc67e) + level1("gb18030", [0xb0, 0xd7], [[0xa1, 0xfe]]) + OTHERS);
  return [...new Set(text)].filter((c) => !(c >= " " && c <= "~") && !known!.has(c));
}

/** Where they are used, and which ones */
export function missingInConfig(config: Config): { where: string; characters: string[] }[] {
  const found: { where: string; characters: string[] }[] = [];
  const check = (where: string, ...texts: (string | undefined)[]) => {
    const characters = missingGlyphs(texts.join(""));
    if (characters.length) found.push({ where, characters });
  };
  for (const item of config.shade) if (item.type === "timer") check(item.name, item.name);
  return found;
}
