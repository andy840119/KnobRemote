// The page has a name for every sound of the device.
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { test } from "node:test";

test("the sounds are the ones of the device", () => {
  const read = (path: string) => readFileSync(new URL(`../${path}`, import.meta.url), "utf8");
  const device = [...read("../components/knob_remote/sounds.h").matchAll(/^ +\{"(\w+)", Timbre/gm)].map(([, id]) => id);
  const page = [...read("src/settings/sounds.ts").matchAll(/\["(\w+)", t\(/g)].map(([, id]) => id);
  assert.ok(device.length > 1);
  assert.deepEqual(page, device);
});
