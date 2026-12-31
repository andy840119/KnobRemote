// The languages have the same keys and values, and the page uses them all. That a key in the sources exists is checked by TypeScript.
import assert from "node:assert/strict";
import { readdirSync, readFileSync } from "node:fs";
import { test } from "node:test";

const read = (path: string) => readFileSync(new URL(`../${path}`, import.meta.url), "utf8");
type Texts = { [key: string]: string | Texts };
const flat = (texts: Texts, prefix = ""): [string, string][] => Object.entries(texts).flatMap(([key, value]) =>
  typeof value === "string" ? [[prefix + key, value] as [string, string]] : flat(value, `${prefix}${key}.`));
const load = (language: string) => new Map(flat(JSON.parse(read(`src/locales/${language}.json`))));
const main = load("zh-TW"), others = { "zh-CN": load("zh-CN"), en: load("en") };
const CHINESE = /[\u4e00-\u9fff]/;
const values = (text: string) => [...text.matchAll(/\{(\w+)\}/g)].map(([, name]) => name).sort();

test("every language has the same keys, with the same values in them", () => {
  assert.ok(main.size > 250);
  for (const [language, texts] of Object.entries(others)) {
    assert.deepEqual([...texts.keys()], [...main.keys()], language);
    for (const [key, text] of main) assert.deepEqual(values(texts.get(key)!), values(text), `${language}: ${key}`);
  }
});

test("the names of the keys are English, in snake_case", () => {
  assert.deepEqual([...main.keys()].filter((key) => !/^[a-z][a-z0-9_]*(\.[a-z0-9_]+)+$/.test(key)), []);
});

test("every key is used, and index.html has no others", () => {
  const html = read("index.html");
  const sources = (readdirSync(new URL("../src", import.meta.url), { recursive: true }) as string[])
    .filter((file) => file.endsWith(".ts")).map((file) => read(`src/${file}`)).join("\n") + html;
  assert.deepEqual([...main.keys()].filter((key) => !sources.includes(`"${key}"`)), [], "not used any more");
  assert.deepEqual([...html.matchAll(/data-i18n(?:-aria-label)?="([^"]*)"/g)].map(([, key]) => key).filter((key) => !main.has(key)), []);
  assert.doesNotMatch(html.replace(/<!--[\s\S]*?-->/g, ""), CHINESE, "a text without a key");
});

// Names that are the same in every language. The spec uses them too.
const NAMES = ["Home", "Page", "Panel", "Control", "Info card", "Control panels", "Entity ID", "HA action", "Knob UX", "English"];

test("no text is written in the sources instead of the languages", () => {
  const found = (readdirSync(new URL("../src", import.meta.url), { recursive: true }) as string[])
    .filter((file) => file.endsWith(".ts") && !file.endsWith("example.ts"))  // the example has names from a user
    .flatMap((file) => read(`src/${file}`).split("\n")
      .filter((line) => !/^\s*(\/\/|\*|\/\*)|new Error\(/.test(line))
      .flatMap((line) => [...line.matchAll(/"([^"]*)"/g)].map(([, text]) => text))
      .filter((text) => /^[‹+ ]*[A-Z][a-z]+(?![A-Za-z-])/.test(text) && !/^(Enter|Escape|Content-Type)$/.test(text))
      .filter((text) => !NAMES.includes(text.replace(/^‹ | \d+$/g, "")))
      .map((text) => `${file}: ${text}`));
  assert.deepEqual(found, []);
  const body = read("index.html").replace(/^[\s\S]*<body>/, "").replace(/<!--[\s\S]*?-->/g, "");
  assert.deepEqual([...body.matchAll(/>([^<]*)</g)].map(([, text]) => text.trim()).filter(Boolean), []);
});

test("no language has characters of another one", () => {
  assert.deepEqual([...others.en.values()].filter((text) => CHINESE.test(text)), []);
  // GB 2312 has the simplified characters only
  const known = new Set(new TextDecoder("gb18030").decode(new Uint8Array(
    Array.from({ length: 72 * 94 }, (_, i) => [0xb0 + Math.floor(i / 94), 0xa1 + i % 94]).flat())));
  assert.deepEqual([...new Set([...others["zh-CN"].values()].join(""))].filter((c) => CHINESE.test(c) && !known.has(c)), []);
});
