// Every text of the page has a translation.
import assert from "node:assert/strict";
import { readdirSync, readFileSync } from "node:fs";
import { test } from "node:test";
import { ENGLISH } from "../src/common/english.ts";
import { toSimplified } from "../src/common/simplified.ts";

const CHINESE = /[\u4e00-\u9fff]/;
const read = (path: string) => readFileSync(new URL(`../${path}`, import.meta.url), "utf8");
const texts = new Set<string>();
for (const file of readdirSync(new URL("../src", import.meta.url), { recursive: true }) as string[]) {
  if (!file.endsWith(".ts") || /english|simplified|i18n/.test(file)) continue;
  const source = read(`src/${file}`);
  for (const [, text] of source.matchAll(/\bt\(("(?:[^"\\]|\\.)*")/g)) texts.add(JSON.parse(text));
  for (const [, text] of source.matchAll(/\bt`([^`]*)`/g)) texts.add(text.replace(/\$\{[^}]*\}/g, "{}"));
}
const html = read("index.html").replace(/<!--[\s\S]*?-->|<(script|style)[\s\S]*?<\/\1>/g, "");
for (const [, text] of html.matchAll(/>([^<]+)</g)) if (CHINESE.test(text)) texts.add(text.trim());
for (const [, text] of html.matchAll(/(?:title|aria-label|placeholder)="([^"]+)"/g)) if (CHINESE.test(text)) texts.add(text);

test("every text has an English one", () => {
  assert.ok(texts.size > 250);
  assert.deepEqual([...texts].filter((text) => !(text in ENGLISH)), []);
  assert.deepEqual(Object.keys(ENGLISH).filter((text) => !texts.has(text)), [], "not used any more");
  for (const [text, english] of Object.entries(ENGLISH))
    assert.equal(english.split("{}").length, text.split("{}").length, text);
});

test("simplified Chinese has no traditional characters left", () => {
  // GB 2312 has the simplified characters only
  const known = new Set(new TextDecoder("gb18030").decode(new Uint8Array(
    Array.from({ length: 72 * 94 }, (_, i) => [0xb0 + Math.floor(i / 94), 0xa1 + i % 94]).flat())));
  const left = new Set([...toSimplified([...texts].join(""))].filter((c) => CHINESE.test(c) && !known.has(c)));
  assert.deepEqual([...left], []);
});
