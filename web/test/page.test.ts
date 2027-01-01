// Opens the built page in a browser, with a device that only exists here. Uses the settings, every hardware test, the preview of the UI library and
// the debug menu.
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { createServer } from "node:http";
import type { AddressInfo } from "node:net";
import { after, before, beforeEach, test } from "node:test";
import { isDeepStrictEqual } from "node:util";
import { type Browser, chromium, type Page } from "playwright";
import type { Command, Debug, Measured } from "../src/debug/api";
import type { Custom, State, Tab, Vibrations } from "../src/hardware-test/api";
import type { DeviceError, Status } from "../src/settings/api";
import type { Config, Timer } from "../src/settings/model";
import type { Command as LibraryCommand, Library } from "../src/ui-library/api";

const PAGE = new URL("../../components/knob_remote/web/index.html", import.meta.url);
const newState = (): State => ({
  active: true,
  tab: "knob", tabs: ["knob", "touch", "display", "vibration", "speaker", "microphone", "lights", "battery", "sd_card"],
  steps_per_turn: 30, position: 3, left: 1, right: 4, lines: [{ pin: 3 }, { pin: 2 }], sound: "idle",
  events: [[1, 1000, "reset", "", 0], [2, 5000, "line", "low", 1], [3, 9000, "step", "", 1], [4, 9500, "swipe", "left", 0]],
  display: { pattern: "indicator", speed: "slow", place: 100, whole: false, limit: 0, brightness: 60, show_fps: false,
    in_step: true, from_bottom: false },
  microphone: { state: "running", left: -40, right: -50 },
  battery: { state: "battery", mv: 3900, percent: 70 },
  sd_card: { state: "idle" },
  lights: { mode: "one_by_one", count: 13, current: 2 },
  motor: { ready: true, checking: false, result: "linear", type: "linear", calibrated: true, can_push_back: true, short: 1, long: 14, customs: [{ name: "點一下", brake: "normal", steps: [[100, 10]] }], hz: [170, 171] },
});

const newConfig = (): Config => ({
  version: 1, system: { ux: "normal", brightness: 80, screen_timeout: 60, vibration: true, language: "zh-TW" } as Config["system"], theme: { hue: 210 },
  pages: [
    { id: "p1", name: "臥室燈", hue: 45, info_control: null, panels: [{ id: "n1", name: "Panel 1", controls: [
      { id: "c1", type: "slider", name: "亮度", icon: "brightness-6", hue: null, layout: { type: "border", angle: 0, width: 100 },
        entity: "light.bedroom", property: "brightness", min: 0, max: 100, step: 5, unit: "%", immediate: true },
      { id: "c2", type: "switch", name: "電燈", icon: "lightbulb", hue: null, layout: { type: "center", angle: 0, width: 60 }, entity: "light.bedroom" }] }] },
    { id: "p2", name: "冷氣", hue: 200, info_control: null, panels: [{ id: "n2", name: "Panel 1", controls: [] }] },
  ],
  shade: [{ id: "s1", type: "brightness" }, { id: "s2", type: "timer", name: "", icon: "", hue: null, seconds: null }, { id: "s3", type: "settings" }],
  timer: { steps: [[180, 15], [300, 30], [600, 60], [1200, 300], [1800, 600], [3600, 900], [7200, 1800], [14400, 3600], [43200, 7200]].map(([until, step]) => ({ until: until!, step: step! })) },
});

const newLibrary = (): Library => ({
  active: false, brightness: 100, ring: "level", middle: "value", button: "text", view: "overlay", ux: "normal", check: false, hue: 45, level: 60, on: false,
  text: "亮度", icon: "lightbulb",
  screen: { width: 4, height: 2, swapped: true, picture: 1 }, events: [[1, 1000, "turn", "right", 2], [2, 2000, "tap", "item", 1]],
});
const newDebug = (): Debug => ({ screen: { width: 4, height: 2, swapped: true }, monitor: { fps: false, chart: false, cpu: false }, redraw: false, recording: "none" });

const newMeasured = (): Measured => ({ pictures: 0, refresh: 16600, tearing: { pictures: 200, torn: 1 } });

let state = newState(), library = newLibrary(), measured = newMeasured(), debugReads = 0, statusReads = 0, debug = newDebug(), commands: string[] = [], screenReads = 0;
let config = newConfig(), status: Status, refused: DeviceError[] = [];
let testing = false;  // is a test running on the device?
const errors: string[] = [];
let browser: Browser, page: Page;
const server = createServer((request, answer) => {
  if (request.url === "/") {
    answer.setHeader("Content-Type", "text/html");
    answer.end(readFileSync(PAGE));
  } else if (request.url === "/api/test" && request.method === "GET") {
    answer.end(JSON.stringify(testing ? state : { active: false }));
  } else if (request.url === "/api/library" && request.method === "GET") {
    answer.end(JSON.stringify(library));
  } else if (request.url === "/api/library") {
    let body = "";
    request.on("data", (part) => { body += part; }).on("end", () => {
      commands.push(body);
      const { do: _, ...values } = JSON.parse(body) as LibraryCommand;
      library = { ...library, ...values };
      answer.end();
    });
  } else if (request.url === "/api/screen") {
    screenReads++;
    answer.end(Buffer.from([0xf8, 0x00, ...Array(14).fill(0)]));  // the first pixel is red
  } else if (request.url === "/api/debug/recording") {
    answer.end('{"rows":[]}');
  } else if (request.url === "/api/debug" && request.method === "GET") {
    debugReads++;
    const isOn = debug.monitor.fps || debug.redraw || debug.recording === "running";
    answer.end(JSON.stringify(isOn ? { ...debug, measured } : debug));
  } else if (request.url === "/api/debug") {
    let body = "";
    request.on("data", (part) => { body += part; }).on("end", () => {
      commands.push(body);
      const { monitor, redraw, record } = JSON.parse(body) as Command, shown = { ...debug.monitor, ...monitor };
      debug.monitor = shown.fps ? shown : { fps: false, chart: false, cpu: false };
      debug.redraw = redraw ?? debug.redraw;
      if (record !== undefined) debug.recording = record ? "running" : "done";
      answer.end();
    });
  } else if (request.url === "/api/test") {
    let body = "";
    request.on("data", (part) => { body += part; }).on("end", () => {
      commands.push(body);
      if (body === "start") testing = true;
      if (body === "stop") testing = false;
      if (body.startsWith("show ")) state.tab = body.slice(5) as Tab;
      if (body.startsWith("motor_set ")) Object.assign(state.motor!, JSON.parse(body.slice(10)));
      answer.end();
    });
  } else if (request.url === "/update" || (request.url === "/api/status" && request.method === "POST")) {
    let body = "";
    request.on("data", (part) => { body += part; }).on("end", () => { commands.push(body); answer.end("Update Successful!"); });
  } else if (request.url === "/api/status") {
    statusReads++;
    answer.end(JSON.stringify(status));
  } else if (request.url === "/api/config" && request.method === "GET") {
    answer.end(JSON.stringify(config));
  } else if (request.url === "/api/config") {
    let body = "";
    request.on("data", (part) => { body += part; }).on("end", () => {
      if (refused.length) answer.statusCode = 422;
      else config = JSON.parse(body);
      answer.end(JSON.stringify({ errors: refused }));
    });
  } else {
    answer.statusCode = 404;
    answer.end();
  }
});

before(async () => {
  await new Promise<void>((done) => server.listen(0, "127.0.0.1", done));
  browser = await chromium.launch({ executablePath: process.env.CHROMIUM_PATH });
});
after(async () => {
  await browser?.close();
  server.close();
});
beforeEach(async () => {
  await page?.close();  // first, so that its last commands do not change the new state
  state = newState();
  library = newLibrary();
  debug = newDebug();
  measured = newMeasured();
  testing = false;
  config = newConfig();
  status = { connected: true, vibration: true, name: "knob" };
  refused = [];
  commands = [];
  errors.length = 0;
  page = await browser.newPage();
  page.on("pageerror", (error) => errors.push(error.message));
  await page.goto(`http://127.0.0.1:${(server.address() as AddressInfo).port}/`);
  await page.locator("#tabs button").first().waitFor();
});

async function sent(command: string) {
  for (let i = 0; i < 100 && !commands.includes(command); i++) await new Promise((done) => setTimeout(done, 20));
  assert.ok(commands.includes(command), `${command} was not sent, only ${commands.join(", ")}`);
}
async function press(name: string, command: string) {
  await page.locator("#test-panel").getByRole("button", { name, exact: true }).click();
  await sent(command);
}
/** A part of System that is not a setting */
async function openTool(name: string) {
  await button("系統").click();
  await button(name).click();
}
async function start() {
  await openTool("硬體測試");
  await page.click("#test-start");
  await page.locator("#test-tabs button").first().waitFor();
}
async function show(tab: Tab) {
  if (!testing) await start();
  await page.click(`#test-tabs [data-key=${tab}]`);
  await page.locator(`#test-tabs [data-key=${tab}][aria-selected=true]`).waitFor();
  assert.deepEqual(await page.locator("[data-tab]:visible").evaluateAll((parts) => parts.map((part) => (part as HTMLElement).dataset.tab)), [tab]);
  assert.deepEqual(errors, []);
}
/** Waits until the device has these settings */
async function saved(isRight: (config: Config) => boolean) {
  for (let i = 0; i < 100 && !isRight(config); i++) await new Promise((done) => setTimeout(done, 20));
  assert.ok(isRight(config), JSON.stringify(config));
}
const button = (name: string) => page.getByRole("button", { name, exact: true });
const field = (name: string) => page.locator("#main label.field", { has: page.locator(`span:text-is("${name}")`) }).locator("input, select, textarea");
const edit = (name: string) => page.locator(".row", { hasText: name }).getByRole("button", { name: "編輯" }).click();
const has = (selector: string, text: string) => page.locator(selector, { hasText: text }).first().waitFor({ timeout: 5000 });

const choose = (name: string) => page.locator("dialog .choice", { has: page.locator(`b:text-is("${name}")`) }).click();

test("settings: change a control and apply", async () => {
  await has("#link.on", "已連上 Home Assistant");
  assert.deepEqual(await page.locator("#tabs button").allTextContents(), ["Home", "下拉欄", "系統"]);
  assert.ok(await page.locator("#apply").isDisabled());
  await edit("臥室燈");
  await field("名稱").fill("床頭燈");
  await has("#tree", "床頭燈");
  await has("#status", "有未套用的修改");
  await field("最大值").fill("0");
  await has("#notes", "最大值要大於最小值");
  await page.click("#apply");
  await has("#status", "還有需要修正的地方");
  await field("最大值").fill("90");
  await page.click("#apply");
  await has("#status", "已套用");
  await saved(({ pages }) => { const c = pages[0].panels[0].controls[0]; return c.name === "床頭燈" && c.type === "slider" && c.max === 90; });
  assert.deepEqual(errors, []);
});

test("settings: in the background the page does not ask the device", async () => {
  const setHidden = (hidden: boolean) => page.evaluate((value) => {
    Object.defineProperty(document, "hidden", { value, configurable: true });
    document.dispatchEvent(new Event("visibilitychange"));
  }, hidden);
  const reads = async (count: number) => {
    for (let i = 0; i < 100 && statusReads < count; i++) await new Promise((done) => setTimeout(done, 20));
    await new Promise((done) => setTimeout(done, 100));  // also none too many
    assert.equal(statusReads, count);
  };
  await page.clock.install();
  await page.reload();
  await has("#link.on", "已連上 Home Assistant");
  statusReads = 0;
  await page.clock.runFor(5000);
  await reads(1);
  await setHidden(true);
  await page.clock.runFor(60000);
  await reads(1);
  status.connected = false;
  await setHidden(false);
  await reads(2);
  await has("#link:not(.on)", "");
  await page.clock.runFor(5000);
  await reads(3);
  assert.deepEqual(errors, []);
});

test("settings: add a page and controls, delete and sort", async () => {
  await button("+ 新增 page").click();
  await choose("空白");
  await page.locator("dialog input").fill("風扇");
  await button("確定").click();
  for (const name of ["滑桿", "開關", "按鈕", "加減滑桿"]) {
    await button("+ 新增 control").click();
    await page.locator("dialog .choice", { has: page.locator(`b:text-is("${name}")`) }).click();
  }
  assert.equal(await page.locator(".preview [data-id]").count(), 4);
  await page.locator("#properties").getByRole("button", { name: "刪除" }).click();
  await page.locator("dialog").getByRole("button", { name: "刪除" }).click();
  assert.equal(await page.locator(".preview [data-id]").count(), 3);
  await button("‹ Home").click();
  await page.locator(".row", { hasText: "風扇" }).locator(".handle").press("ArrowUp");
  assert.deepEqual(await page.locator(".row .name").allTextContents(), ["臥室燈", "風扇", "冷氣"]);
  assert.deepEqual(errors, []);
});

test("settings: every type of control", async () => {
  await edit("冷氣");
  const add = async (name: string, values: Record<string, string>) => {
    await button("+ 新增 control").click();
    await page.locator("dialog .choice", { has: page.locator(`b:text-is("${name}")`) }).click();
    for (const [label, value] of Object.entries(values)) await field(label).fill(value);
  };
  await add("感測器", { "Entity ID": "sensor.humidity", 單位: "%" });
  await field("小數位數").selectOption("1");
  assert.match((await page.locator("#notes").textContent())!, /只有唯讀/);
  await add("選單", { "Entity ID": "climate.living" });
  assert.match((await page.locator("#notes").textContent())!, /類型不符合/);
  await field("調整項目").selectOption("hvac_mode");
  await add("文字選單", { "Entity ID": "text.sign", "可以選的文字，一行一個": "營業中\n\n 休息中 " });
  await add("顏色", { "Entity ID": "light.bedroom" });
  for (const [name, entity] of [["日期", "date.day"], ["時間", "time.alarm"], ["日期和時間", "datetime.day"], ["二元感測器", "binary_sensor.window"],
    ["事件", "event.button"], ["裝置追蹤器", "person.me"], ["天氣", "weather.home"]]) await add(name, { "Entity ID": entity });
  assert.equal(await page.locator(".preview [data-id]").count(), 11);
  await page.click("#apply");
  await has("#status", "已套用");
  await saved(({ pages }) => pages[1].panels[0].controls.length === 11);
  const controls = config.pages[1].panels[0].controls;
  assert.deepEqual(controls.map((c) => c.type), ["sensor", "select", "text_select", "color", "date", "time", "datetime", "binary_sensor", "event", "device_tracker", "weather"]);
  const [sensor, select, text] = controls;
  assert.deepEqual([sensor.type === "sensor" && [sensor.unit, sensor.decimals], select.type === "select" && select.source, text.type === "text_select" && text.options],
    [["%", 1], "hvac_mode", ["營業中", "休息中"]]);
  await button("Info card").click();
  assert.equal(await page.locator("#main select").last().locator("option").count(), 7);  // without the five that can only be read
  assert.deepEqual(errors, []);
});

test("settings: control groups, templates, copy and paste", async () => {
  await edit("冷氣");
  await button("+ 新增 control").click();
  await choose("空調");
  await button("+ 新增 control").click();
  await choose("按鈕");
  await field("Entity ID").fill("script.night");
  await page.locator("#tree .group .name").first().click();
  await field("空調 的 Entity ID").fill("climate.living");
  assert.equal(await field("最小值").count(), 0);  // fixed
  // Within the group, and the group as a whole
  await page.locator(".group .handle").nth(1).press("ArrowDown");
  await page.locator(".group > .handle").press("ArrowDown");
  await page.locator("#tree .group .name").first().click();
  await button("複製").last().click();
  await button("貼上「目前溫度」").click();
  await field("Entity ID").fill("climate.living");
  await page.locator("#tree").getByRole("button", { name: "複製" }).click();
  await button("+ 新增 panel").click();
  await choose("燈光");
  await field("燈光 的 Entity ID").fill("light.bedroom");
  await page.click("#apply");
  await has("#status", "已套用");
  await saved(({ pages }) => pages[1].panels.length === 3);
  const [first, copy, lights] = config.pages[1].panels;
  assert.deepEqual(first.controls.map((c) => c.type), ["button", "sensor", "slider", "select", "select", "sensor"]);
  assert.deepEqual(first.controls.map((c) => Boolean(c.group)), [false, true, true, true, true, false]);
  assert.ok(first.controls.slice(1).every((c) => "entity" in c && c.entity === "climate.living"));
  assert.deepEqual(copy.controls.map((c) => c.type), first.controls.map((c) => c.type));
  assert.equal(new Set([...first.controls, ...copy.controls].map((c) => c.id)).size, 12);
  assert.notEqual(copy.groups![0].id, first.groups![0].id);
  assert.deepEqual(lights.controls.map((c) => c.type), ["slider", "switch", "slider", "color"]);
  await button("刪除整組").click();
  await page.locator("dialog").getByRole("button", { name: "刪除" }).click();
  assert.equal(await page.locator(".preview [data-id]").count(), 0);
  assert.deepEqual(errors, []);
});

test("settings: the preview has the thin lines and ticks of the device", async () => {
  await edit("臥室燈");
  const preview = page.locator(".preview"), ring = config.pages[0].panels[0].controls.filter((c) => c.layout.type === "border").length;
  assert.equal(await preview.locator(".seam").count(), 2 * ring + 2);  // with the button at the bottom
  assert.equal(await preview.locator('.seam:not([stroke-width="2"])').count(), 0);
  const ticks = preview.locator('path[stroke-width="16"], path[stroke-width="10"]');
  assert.equal(await ticks.count(), 0);
  await button("+ 新增 panel").click();
  await choose("空白");
  assert.equal(await ticks.count(), 2);
  assert.deepEqual(errors, []);
});

test("settings: move a control in the preview", async () => {
  await edit("臥室燈");
  const box = (await page.locator(".preview").boundingBox())!, middle = [box.x + box.width / 2, box.y + box.height / 2] as const;
  await page.mouse.move(middle[0], middle[1] - box.height * 0.39);
  await page.mouse.down();
  await page.mouse.move(middle[0] + box.width * 0.39, middle[1], { steps: 5 });
  await page.mouse.up();
  assert.equal(await field("角度").inputValue(), "90");
  assert.deepEqual(errors, []);
});

test("settings: place things on the info card", async () => {
  await edit("臥室燈");
  await button("Info card").click();
  await field("排版").selectOption("free");
  assert.equal(await page.locator("#tree .row").count(), 4);  // what the device shows by itself
  await button("+ 固定文字").click();
  await field("文字").fill("一二三四五六七八");
  await field("寬").fill("100");
  await field("文字大小").selectOption("24");
  const lines = () => page.locator(".preview .item.selected text").allTextContents();
  assert.deepEqual(await lines(), ["一二三…"]);
  await field("高").fill("60");
  assert.deepEqual(await lines(), ["一二三四", "五六七八"]);
  const box = (await page.locator(".preview").boundingBox())!, px = box.width / 372, at = (x: number, y: number) => [box.x + (x + 6) * px, box.y + (y + 6) * px] as const;
  await page.mouse.move(...at(180, 180));
  await page.mouse.down();
  await page.mouse.move(...at(100, 250), { steps: 5 });
  await page.mouse.up();
  assert.deepEqual([await field("X").inputValue(), await field("Y").inputValue()], ["100", "250"]);
  await page.mouse.move(...at(150, 280));
  await page.mouse.down();
  await page.mouse.move(...at(170, 290), { steps: 5 });
  await page.mouse.up();
  assert.deepEqual([await field("寬").inputValue(), await field("高").inputValue()], ["120", "70"]);
  await page.mouse.move(...at(110, 255));
  await page.mouse.down();
  await page.mouse.move(...at(-200, 255), { steps: 5 });  // it stays in the round screen
  await page.mouse.up();
  const x = Number(await field("X").inputValue());
  assert.ok(x > 60 && x < 110, `${x}`);
  await button("+ Entity 的數值").click();
  await page.click("#apply");
  await has("#status", "還有需要修正的地方");
  await field("Entity ID").fill("sensor.humidity");
  await button("+ 只用在 info card 的 control").click();
  await choose("開關");
  await field("Entity ID").fill("switch.lamp");
  await page.click("#apply");
  await has("#status", "已套用");
  await saved(({ pages }) => pages[0].info_items?.length === 6);
  const [saved1] = config.pages;
  assert.deepEqual(saved1.info_items!.map((item) => item.type), ["icon", "text", "value", "text", "text", "value"]);
  assert.deepEqual([saved1.info_items![2].entity, saved1.info_items![2].attribute], ["light.bedroom", "brightness"]);
  assert.equal(saved1.info_control, saved1.info_own!.id);
  assert.deepEqual(errors, []);
});

test("settings: what the device refuses", async () => {
  refused = [{ where: "c2", code: "entity_type" }];
  await edit("臥室燈");
  await field("名稱").fill("床頭燈");
  await page.click("#apply");
  await page.locator("#tree .bad").waitFor();
  assert.equal(config.pages[0].panels[0].controls[0].name, "亮度");
  assert.deepEqual(errors, []);
});

test("settings: info card, system, and the brightness set on the device", async () => {
  await edit("臥室燈");
  await button("Info card").click();
  await field("選擇").selectOption("c2");
  await has(".preview text", "開啟");
  await button("‹ Home").click();
  await button("系統").click();
  status.brightness = 45;
  await button("螢幕").click();
  await page.waitForFunction(() => document.querySelector<HTMLInputElement>("#main input[type=range]")?.value === "45", null, { timeout: 8000 });
  await button("操作與回饋").click();
  await field("操作模式").selectOption("knob");
  await page.click("#apply");
  await saved(({ system, pages }) => system.ux === "knob" && system.brightness === 45 && pages[0].info_control === "c2");
  assert.deepEqual(errors, []);
});

test("settings: the System page", async () => {
  Object.assign(status, { has_battery: true, speaker: true, update: true, volume: 40, night_brightness: 20, built: "2026-12-29", esphome: "2026.12.0" });
  await page.reload();
  await button("系統").click();
  assert.deepEqual(await page.locator("#system-list h3, #system-list button").allTextContents(),
    ["設定", "操作與回饋", "螢幕", "聲音", "電池", "名稱與語言", "備份", "韌體與維護", "應用程式", "倒數計時", "工程測試", "硬體測試", "UI 元件庫"]);
  await button("聲音").click();
  await page.waitForFunction(() => document.querySelector<HTMLInputElement>("#main input[type=range]")?.value === "40", null, { timeout: 8000 });
  await field("時間到的音效").selectOption("bell");
  await field("音量").fill("55");
  await button("在裝置上試聽").click();
  await sent("sound bell 55");
  await button("螢幕").click();
  await page.getByLabel("夜間使用另一個亮度").check();
  await field("夜間開始").fill("23:30");
  await field("使用電池時").selectOption("15");
  await button("名稱與語言").click();
  await field("名稱").fill("Bed room");
  await button("備份").click();
  await page.click("#apply");  // opens the item with the mistake
  await has("#status", "還有需要修正的地方");
  await has("#name-error", "裝置名稱只能用");
  await field("名稱").fill("bedroom");
  const zone = field("時區");
  await zone.selectOption("Asia/Taipei");
  await page.click("#apply");
  await saved(({ system }) => system.time_zone?.standard === -8 * 3600);
  assert.deepEqual(config.system, { ux: "normal", brightness: 80, night: true, night_from: "23:30", night_to: "07:00", night_brightness: 20, screen_timeout: 60,
    battery_timeout: 15, vibration: true, volume: 55, timer_sound: "bell", name: "bedroom", language: "zh-TW", time_zone: { id: "Asia/Taipei", standard: -28800 } });
  await zone.selectOption("Europe/Berlin");
  await page.click("#apply");
  await saved(({ system }) => system.time_zone?.id === "Europe/Berlin");
  assert.deepEqual(config.system.time_zone, { id: "Europe/Berlin", standard: -3600, summer: -7200, start: [3, 5, 0, 7200], end: [10, 5, 0, 10800] });
  await zone.selectOption("America/New_York");
  await page.click("#apply");
  await saved(({ system }) => system.time_zone?.id === "America/New_York");
  assert.deepEqual(config.system.time_zone, { id: "America/New_York", standard: 18000, summer: 14400, start: [3, 2, 0, 7200], end: [11, 1, 0, 7200] });
  await button("韌體與維護").click();
  await page.getByText("ESPHome 2026.12.0").waitFor();
  await button("重新啟動").click();
  await page.locator("dialog").getByRole("button", { name: "重新啟動" }).click();
  await sent("restart");
  await page.locator("dialog").getByRole("button", { name: "關閉" }).click();
  await button("更新韌體").click();
  await page.locator("dialog input[type=file]").setInputFiles({ name: "knob.ota.bin", mimeType: "application/octet-stream", buffer: Buffer.from("firmware") });
  await button("開始更新").click();
  await page.getByText("更新完成").waitFor();
  assert.ok(commands.some((command) => command.includes("firmware")));
  await button("取消").click();
  await button("清除設定").click();
  await button("清除").click();
  await page.click("#apply");
  await saved(({ pages }) => !pages.length);
  assert.deepEqual(errors, []);
});

test("settings: the voltages of the battery", async () => {
  Object.assign(status, { has_battery: true, use_adc_battery_calculator: true, battery_state: "usb", battery_default_empty_mv: 3400, battery_default_full_mv: 4150 });
  await page.reload();
  await button("系統").click();
  await button("電池").click();
  await has("#battery-now", "用 USB 供電");
  assert.equal(await button("還沒有紀錄").count(), 2);
  assert.deepEqual([await field("最高").inputValue(), await field("最低").inputValue()], ["4.15", "3.4"]);  // from the YAML
  assert.ok(await button("恢復預設").isDisabled());
  Object.assign(status, { battery_state: "battery", battery_mv: 4000, battery_percent: 82, battery_lowest_mv: 3448, battery_highest_mv: 4123 });
  await page.locator("#battery-now", { hasText: "現在 4.00 V，裝置顯示 82%" }).waitFor({ timeout: 8000 });
  await button("填入最高紀錄 4.12 V").click();
  await field("最低").fill("4.1");
  await has("#battery-error", "至少比 0% 高");
  await button("螢幕").click();
  await page.click("#apply");  // opens the item with the mistake
  await has("#status", "還有需要修正的地方");
  await button("填入最低紀錄 3.45 V").click();
  await page.click("#apply");
  await saved(({ system }) => system.battery_empty === 3450 && system.battery_full === 4120);
  await button("恢復預設").click();
  assert.equal(await field("最高").inputValue(), "4.15");
  await page.click("#apply");
  await saved(({ system }) => !("battery_empty" in system) && !("battery_full" in system));
  await button("清除紀錄（換電池時）").click();
  await sent("battery reset");
  // With a sensor for the level there are no voltages, and without a battery nothing at all
  status = { ...status, use_adc_battery_calculator: false, battery_mv: undefined, battery_percent: 64 };
  await page.reload();
  await button("系統").click();
  await button("電池").click();
  await has("#battery-now", "現在 64%");
  assert.equal(await page.locator("#system-battery input, #system-battery button").count(), 0);
  status = { ...status, has_battery: false };
  await page.reload();
  await button("系統").click();
  await button("聲音").waitFor();
  await has("#link", "已連上 Home Assistant");
  assert.equal(await button("電池").count(), 0);
  assert.deepEqual(errors, []);
});

test("settings: the pull-down shade", async () => {
  await button("下拉欄").click();
  await sent(`shade ${config.shade[0].id}`);  // it opens on the device
  await has(".preview text", "80%");
  await button("+ 新增項目").click();
  assert.equal(await page.locator("dialog .choice", { hasText: "音量" }).count(), 0);  // the device has no speaker
  assert.equal(await page.locator("dialog .choice", { hasText: "亮度" }).count(), 0);  // it is already there
  await choose("固定時間的倒數計時");
  await has("#shade-list .selected", "倒數計時");
  await field("名稱").fill("泡麵");
  await field("分").fill("0");
  await field("秒").fill("0");
  await has("#notes", "時間要大於 0");
  await page.click("#apply");
  await has("#status", "還有需要修正的地方");
  await field("分").fill("4");
  await field("秒").fill("30");
  await button("noodles").click();
  await field("配色").selectOption("hue");
  await has(".preview text", "泡麵");
  await has("#shade-list .selected", "04:30");
  await page.locator("#shade-list [data-handle]").last().press("ArrowUp");
  await page.click("#apply");
  await saved(({ shade }) => shade.length === 4);
  const { id: _, ...noodles } = config.shade[2] as Timer;
  assert.deepEqual(noodles, { type: "timer", name: "泡麵", icon: "noodles", hue: 45, seconds: 270 });
  assert.deepEqual(config.shade.map(({ type }) => type), ["brightness", "timer", "timer", "settings"]);

  // The neighbour in the preview is selected with a click
  await page.locator(".preview .part").last().click({ position: { x: 90, y: 90 } });
  await has("#shade-list .selected", "設定");
  await button("刪除").click();
  await page.locator("dialog").getByRole("button", { name: "刪除" }).click();
  await field("時間").waitFor({ state: "detached" });
  await button("+ 新增項目").click();
  await choose("關閉螢幕");
  await has(".preview text", "1 分鐘");
  status.screen_timeout = 300;  // changed on the device in the meantime
  await page.locator(".preview text", { hasText: "5 分鐘" }).waitFor({ timeout: 8000 });
  assert.equal(await page.locator("#shade-list .row").count(), 4);
  await page.click("#apply");
  await saved(({ shade, system }) => shade[3]?.type === "screen_off" && system.screen_timeout === 300);
  await sent(`shade ${config.shade[3].id}`);
  commands.length = 0;
  await button("Home").click();
  await sent("shade close");
  assert.deepEqual(errors, []);
});

test("settings: how much one step of the knob adds to a timer", async () => {
  await button("系統").click();
  await button("倒數計時").click();
  const parts = page.locator("#timer-steps .step"), texts = () => parts.locator("b").allTextContents();
  assert.deepEqual(await texts(), ["15 秒", "30 秒", "1 分鐘", "5 分鐘", "10 分鐘", "15 分鐘", "30 分鐘", "1 小時", "2 小時"]);
  await has("#timer-example", "轉 10 格到 1 小時");
  await parts.nth(2).click();
  await button("刪除這一段").click();
  assert.equal(await parts.count(), 8);
  await has("#timer-steps .selected", "20 分鐘");  // the next one takes its place
  await button("切成兩段").click();
  await has("#timer-steps .selected", "15 分鐘");
  await field("到").first().fill("4");
  await has("#timer-example", "要比前一段長");
  await button("螢幕").click();
  await page.click("#apply");  // opens the item with the mistake
  await has("#status", "還有需要修正的地方");
  await field("到").first().fill("8");
  await field("每格").first().fill("20");
  await page.getByLabel("每格的單位").selectOption("1");
  await button("+ 在最後加一段").click();
  await has("#timer-steps .selected", "14 小時");
  await page.click("#apply");
  await saved(({ timer }) => timer?.steps.length === 10);
  assert.deepEqual(config.timer.steps.slice(1, 4), [{ until: 300, step: 30 }, { until: 480, step: 20 }, { until: 1200, step: 300 }]);
  await button("恢復預設").click();
  assert.equal(await parts.count(), 9);
  assert.deepEqual(errors, []);
});

test("settings: a device from before the shade could be changed", async () => {
  delete (config as Partial<Config>).shade;
  delete (config as Partial<Config>).timer;
  await page.reload();
  await button("下拉欄").click();
  assert.deepEqual(await page.locator("#shade-list .name").allTextContents(), ["亮度", "倒數計時", "設定"]);
  assert.ok(await page.locator("#apply").isDisabled());
});

test("settings: the languages of the page", async () => {
  await button("系統").click();
  await button("名稱與語言").click();
  await field("語言").selectOption("en");
  assert.equal(await page.locator("#apply").textContent(), "套用設定");
  await page.click("#apply");
  await page.getByRole("button", { name: "Shade" }).waitFor();  // it is loaded again
  assert.equal(await page.locator("#apply").textContent(), "Apply settings");
  assert.equal(await page.locator("html").getAttribute("lang"), "en");
  await has("#status", "The device has the same settings");
  await page.getByText("臥室燈").waitFor();  // a name from the user stays
  // No Chinese is left in the pages, other than names and the languages
  for (const tab of ["System", "Screen", "Name and language", "Backup", "Firmware and maintenance", "Countdown", "Hardware test", "UI library", "Shade"]) {
    await button(tab).click();
    const text = (await page.locator("body").innerText()).replace(/繁體中文|简体中文|臥室燈|冷氣/g, "");
    assert.doesNotMatch(text, /[\u4e00-\u9fff]/);
  }
  await button("System").click();
  await button("Name and language").click();
  await field("Language").selectOption("zh-CN");
  await page.click("#apply");
  await button("下拉栏").waitFor();
  assert.equal(await page.locator("#apply").textContent(), "应用设置");
  // The device decides, also in a browser that had another language
  config.system.language = "zh-TW";
  await page.reload();
  await button("下拉欄").waitFor();
});

test("settings: characters that the device does not have", async () => {
  assert.equal(await page.locator("#missing").isVisible(), false);
  config.pages[0].name = "喆的房间 é ℃";
  await page.reload();
  await has("#missing", "喆 é ℃ (喆的房间 é ℃)");
});

test("settings: Theme", async () => {
  const theme = (name: string) => page.locator("#theme label.field", { has: page.locator(`span:text-is("${name}")`) }).locator("select");
  await button("主題").click();
  await theme("深淺色").selectOption("light");
  await theme("Home").selectOption("hue");
  await edit("臥室燈");
  assert.equal(await page.locator(".preview circle").first().getAttribute("fill"), "#f4f5f7");
  await theme("這個 page").selectOption("none");
  await page.click("#apply");
  await saved(({ theme, pages }) => theme.light === true && theme.home_hue === 45 && pages[0].hue === -1);
  assert.deepEqual(errors, []);
});

test("tests: start, stop, leave the tab, and ended by the device", async () => {
  await openTool("硬體測試");
  assert.deepEqual(commands, [], "nothing starts before the user wants it");
  await start();
  await page.click("#test-stop");
  await sent("stop");
  await page.locator("#test-start").waitFor();
  commands = [];
  await start();
  await button("Home").click();
  await sent("stop");
  assert.ok(await page.locator("#hardware-test").isHidden());
  await start();
  testing = false;
  await has("#test-end-message", "裝置已經結束測試");
  assert.deepEqual(errors, []);
});

test("knob: counts, log and comparison", async () => {
  await show("knob");
  await has("#counts", "往右的格數4");
  await has("#log", "訊號  GPIO2 ↓ 低");
  assert.ok(!(await page.textContent("#log"))?.includes("手勢"), "gestures belong to the touch test");
  await press("重新計數", "reset");
  // One whole step: the first line closes for 40 ms, and the other one touches when it opens
  await page.locator("#modes button").first().click();
  state.events = [...state.events, [5, 100000, "line", "high", 1], [6, 200000, "line", "low", 1], [7, 240000, "line", "low", 0],
    [8, 240200, "line", "high", 0], [9, 240300, "line", "high", 1], [10, 240400, "step", "", 1]];
  await has("#contacts", "完整轉一格1 格1 次40–40 ms1 次");
});

test("touch: finger and gestures", async () => {
  state.touch = [100, 120];
  await show("touch");
  await has("#log", "手勢  往左滑");
  await page.locator('.screen circle[cx="100"][cy="120"]').waitFor();
});

test("display: patterns, brightness and how pictures are sent", async () => {
  await show("display");
  await press("棋盤格", "display pattern checker");
  await press("快", "display speed fast");
  await press("10", "display limit 10");
  await press("等螢幕的更新訊號", "display in_step 0");
  await press("從下往上送", "display from_bottom 1");
  await page.locator("#brightness").fill("25");
  await sent("display brightness 25");
  await page.click("#display-measure");
  assert.equal(await page.getByLabel("FPS", { exact: true }).isVisible(), true, "measuring is in the debug menu");
});

test("vibration: both lengths and the motor", async () => {
  await show("vibration");
  await press("測試短震動", "vibrate_short");
  await press("測試長震動", "vibrate_long");
  await press("檢查馬達", "motor_check");
  await has("#motor", "量到 170 Hz 和 171 Hz");
  await page.getByLabel("種類").selectOption("rotating");
  await sent("motor_type rotating");
  assert.equal(await page.locator("#motor-short option").count(), 124, "123 effects and a custom one");
  commands = [];
  await page.getByLabel("短震動", { exact: true }).selectOption("7");
  await hasVibrations({ short: 7, long: 14 });
  await page.getByLabel("長震動", { exact: true }).selectOption("點一下");
  await hasVibrations({ short: 7, long: 128 });
  assert.ok(commands.every((command) => command.startsWith("motor_set ")), "choosing does not vibrate");
});

/** The device has these vibrations now */
async function hasVibrations(part: Partial<Vibrations>) {
  const now = () => Object.fromEntries(Object.keys(part).map((key) => [key, state.motor![key as keyof Vibrations]]));
  for (let i = 0; i < 100 && !isDeepStrictEqual(now(), part); i++) await new Promise((done) => setTimeout(done, 20));
  assert.deepEqual(now(), part);
}
const custom = (n: number) => page.getByRole("group", { name: `自訂 ${n}` });
const step = (n: number) => page.getByRole("group", { name: `第 ${n} 段` });
const click = (name: string) => page.locator("#test-panel").getByRole("button", { name, exact: true }).click();

test("vibration: custom ones", async () => {
  await show("vibration");
  await has("#swing", "擺動一次約 5.9 ms");
  await custom(1).getByRole("button", { name: "測試" }).click();
  await sent("motor_play 128");

  // A second one starts as a copy of the first
  await custom(1).getByRole("button", { name: "編輯" }).click();
  await click("複製成新的一組");
  await page.getByLabel("名稱").fill("輕點");
  await page.getByLabel("力道").fill("60");
  await page.getByLabel("煞車").selectOption("strong");
  await click("加一段");
  await step(2).getByLabel("力道").fill("0");
  await step(2).getByLabel("時間").fill("9999");
  await custom(2).getByRole("button", { name: "測試" }).click();
  await sent("motor_play 129");
  const first: Custom = { name: "點一下", brake: "normal", steps: [[100, 10]] };
  const second: Custom = { name: "輕點", brake: "strong", steps: [[60, 10], [0, 500]] };
  await hasVibrations({ customs: [first, second] });
  assert.equal(commands.at(-1), "motor_play 129", "everything is saved before it plays");

  // The used one cannot be deleted, and it moves up when the first one is deleted
  await page.getByLabel("短震動", { exact: true }).selectOption("輕點");
  assert.ok(await page.getByRole("button", { name: "使用中，不能刪除" }).isDisabled());
  await custom(1).getByRole("button", { name: "編輯" }).click();
  await click("刪除這組");
  await hasVibrations({ short: 128, customs: [second] });

  // A change from another page, and a motor that cannot brake
  state.motor = { ...state.motor!, type: "rotating", customs: [{ name: "別頁", brake: "off", steps: [[30, 20]] }] };
  await has("#customs", "別頁");
  await custom(1).getByRole("button", { name: "編輯" }).click();
  assert.equal(await page.getByLabel("煞車").isVisible(), false);
});

test("vibration: pushing back", async () => {
  await show("vibration");
  await custom(1).getByRole("button", { name: "編輯" }).click();
  await page.getByLabel("煞車").selectOption("manual");
  await hasVibrations({ customs: [{ name: "點一下", brake: "manual", steps: [[100, 10], [-100, 9]] }] });
  await page.getByLabel("煞車").selectOption("normal");
  await hasVibrations({ customs: [{ name: "點一下", brake: "normal", steps: [[100, 10], [0, 9]] }] });
  // A new one swings once and back, at the frequency of the motor
  await custom(1).getByRole("button", { name: "收起" }).click();
  await click("加一組");
  await hasVibrations({ customs: [state.motor!.customs[0], { name: "", brake: "manual", steps: [[100, 6], [-100, 5]] }] });
});

test("vibration: how long the motor moves", async () => {
  // 40 ms of 170 Hz that get quieter to 20 %, after some noise
  const samples = Array.from({ length: 800 }, (_, i) => {
    const ms = (i - 200) / 2;
    return Math.round(ms < 0 ? (i % 3) - 1 : 100 * Math.exp((-ms / 40) * Math.log(5)) * Math.cos((2 * Math.PI * 170 * ms) / 1000));
  });
  state.motor!.recording = { state: "idle" };
  await show("vibration");
  await custom(1).getByRole("button", { name: "測試" }).click();
  await page.click("#record");
  await sent("motor_record 128");
  state.motor!.recording = { state: "recording" };
  await has("#record-message", "錄音中");
  state.motor!.recording = { state: "done", rate: 2000, loudness: 10000, samples };
  await has("#recordings", "點一下");
  const [, ms, swings] = /約 (\d+) ms，約晃了 (\d+) 下/.exec(await page.textContent("#recordings") ?? "")!.map(Number);
  assert.ok(Math.abs(ms - 40) <= 4 && Math.abs(swings - 7) <= 1, `${ms} ms, ${swings}`);
  await page.click("#record");
  state.motor!.recording = { state: "recording" };
  await has("#record-message", "錄音中");
  state.motor!.recording = { state: "failed" };
  await has("#record-message", "沒有錄到聲音");
});

test("vibration: export and import", async () => {
  await show("vibration");
  const [download] = await Promise.all([page.waitForEvent("download"), click("匯出")]);
  const content = readFileSync(await download.path(), "utf8");
  const { customs } = newState().motor!;
  assert.deepEqual(JSON.parse(content), { format: "knobremote-vibration", version: 1, motor: { type: "linear", hz: 171 }, short: 1, long: 14, customs });

  const choose = (text: string) => page.setInputFiles("#import-file", { name: "vibration.json", mimeType: "application/json", buffer: Buffer.from(text) });
  for (const [text, reason] of [["oops", "這不是 JSON 檔案"], ["{}", "這不是震動設定的檔案"], [content.replace('"short": 1,', '"short": 129,'), "短震動或長震動不正確"],
    [content.replace("100,", "101,"), "第 1 組自訂震動不正確"]]) {
    await choose(text);
    await has("#file-message", reason);
  }
  await hasVibrations({ short: 1, long: 14, customs });
  assert.ok(!commands.some((command) => command.startsWith("motor_set ")), "a wrong file changes nothing");

  await choose(content.replace('"linear"', '"rotating"').replace('"short": 1,', '"short": 128,').replace("點一下", "別塊板子"));
  await has("#file-message", "已匯入 1 組自訂震動。這個檔案是在轉子馬達上做的");
  await hasVibrations({ short: 128, customs: [{ ...customs[0], name: "別塊板子" }] });
  await click("復原匯入");
  await hasVibrations({ short: 1, customs });
});

test("vibration: without a chip there are only two buttons", async () => {
  delete state.motor;
  await show("vibration");
  await press("短震動", "vibrate_short");
  assert.equal(await page.locator("#motor").isVisible(), false);
});

test("speaker: plays and shows a failure", async () => {
  await show("speaker");
  await press("播放測試音", "sound");
  state.sound = "failed";
  await has("#sound-message", "沒有播放完成");
});

test("microphone: levels and their range", async () => {
  await show("microphone");
  await has("#levels", "左-40 dB-40 dB-40 dB");
  state.microphone = { state: "running", left: -20, right: -50 };
  await has("#levels", "左-20 dB-40 dB-20 dB");
  await page.click("#levels-reset");
  await has("#levels", "左-20 dB-20 dB-20 dB");
});

test("lights: modes and the lit LED", async () => {
  await show("lights");
  await press("紅色", "lights red");
  assert.equal(await page.locator('.screen circle[r="15"][fill="#fff"]').count(), 1);
});

test("battery: voltage and range", async () => {
  await show("battery");
  await has("#battery", "約 70%");
  state.battery = { state: "usb", mv: 4600 };
  await has("#battery", "最低3.90 V最高4.60 V");
});

test("SD card: runs, passes and says what is wrong", async () => {
  await show("sd_card");
  await press("測試讀寫", "sd_card");
  state.sd_card = { state: "testing" };
  await has("#sd-card-message", "測試中");
  assert.equal(await page.locator("#sd-card-start").isDisabled(), true);
  state.sd_card = { state: "passed", mb: 31914 };
  await has("#sd-card-message", "讀寫正常，測試檔案已經刪除。卡片容量約 31.9 GB。");
  await has(".screen", "讀寫正常");
  state.sd_card = { state: "failed", error: "format" };
  await has("#sd-card-message.bad", "格式化成 FAT32");
  assert.equal(await page.locator("#sd-card-start").isDisabled(), false);
});

test("log: restart of the device and download", async () => {
  await show("knob");
  state.events = [[1, 100, "reset", "", 0]];
  await has("#log", "── 裝置重新啟動 ──");
  const [download] = await Promise.all([page.waitForEvent("download"), page.click("#download")]);
  const content = readFileSync(await download.path(), "utf8");
  assert.ok(content.startsWith("右 4，左 1\n完整轉一格："), content);
});

async function openLibrary() {
  await openTool("UI 元件庫");
  await sent('{"active":true}');
  await has("#library-list [aria-pressed=true]", "全螢幕 UI");
}

test("UI library: every example, and what it uses", async () => {
  await openLibrary();
  await has("#library-parts", "container-overlay、ring-level、middle-value、ring-bottom-button");
  await has("#library-log", "轉動  往右 2 格\n點選  第 2 個");
  const choose = page.getByLabel("範例");
  const tryAll = async () => {
    const keys = await choose.locator("option:not([disabled])").evaluateAll((options) => options.map((option) => (option as HTMLOptionElement).value));
    for (const key of keys) {
      const before = commands.length;
      await choose.selectOption(key);
      for (let i = 0; i < 100 && commands.length === before; i++) await new Promise((done) => setTimeout(done, 20));
      assert.equal(commands.length, before + 1);
      assert.equal(await choose.inputValue(), key);
    }
    return keys.length;
  };
  assert.equal(await tryAll(), 19);
  await page.getByLabel("外圈").selectOption("alert");
  await page.waitForFunction(() => (document.getElementById("library-example") as HTMLSelectElement).value === "custom");
  await page.click("#library-list [data-key=panel]");
  await sent('{"view":"few"}');
  await has("#library-list [aria-pressed=true]", "Panel");
  assert.equal(await tryAll(), 7)
  await choose.selectOption("few");
  await has("#library-parts", "panel-layout");
  await page.click("#library-ux [data-key=knob]");
  await sent('{"ux":"knob"}');
  await has("#library-try", "轉動或慢慢拖動會移動白框");
  await has("#library-parts", "panel-layout");
  assert.equal(await page.locator("#library-ring").isVisible(), false, "a panel has no ring to choose");
  await page.click("#library-list [data-key=overlay]");
  await sent('{"view":"overlay"}');
  await has("#library-list [aria-pressed=true]", "全螢幕 UI");
  await page.click("#library-list [data-key=panel]");
  await has("#library-list [aria-pressed=true]", "Panel");
  await page.click("#library-list [data-key=home]");
  await sent('{"view":"home"}');
  await has("#library-parts", "container-info-card");
  assert.equal(await tryAll(), 2);
  assert.equal(await page.locator("#library-ux").isVisible(), false, "only a panel has two ways to operate it");
  await page.getByLabel("正在充電").check();
  await sent('{"on":true}');
  await page.getByRole("button", { name: "上滑" }).click();
  await sent('{"do":"swipe_up"}');
  assert.deepEqual(errors, []);
});

test("UI library: values and operations", async () => {
  await openLibrary();
  await page.getByLabel("裝置的螢幕亮度").fill("40");
  await sent('{"brightness":40}');
  await page.getByLabel("外圈").selectOption("spectrum");
  await sent('{"ring":"spectrum"}');
  await page.locator("#ui-library").getByLabel("色相", { exact: true }).fill("200");
  await sent('{"hue":200}');
  await page.getByLabel("沒有顏色").check();
  await sent('{"hue":-1}');
  await page.locator("#library-text").fill("客廳");
  await page.keyboard.press("Tab");
  await sent('{"text":"客廳"}');
  await page.click("#library-icons [data-key=fan]");
  await sent('{"icon":"fan"}');
  await page.getByRole("button", { name: "往左轉" }).click();
  await sent('{"do":"turn_left"}');
  assert.deepEqual(errors, []);
});

test("UI library: the debug menu pauses the copy of the screen", async () => {
  await openLibrary();
  assert.equal(await page.locator("#library-picture .paused-note").isVisible(), false);
  await page.getByRole("button", { name: "除錯" }).click();
  await page.getByLabel("FPS", { exact: true }).check();
  await has("#library-picture .paused-note", "預覽已暫停");
  const before = screenReads;
  library.screen!.picture++;
  await new Promise((done) => setTimeout(done, 1500));
  assert.equal(screenReads, before, "the copy of the screen waits");
  await page.getByLabel("FPS", { exact: true }).uncheck();
  await page.locator("#library-picture .paused-note").waitFor({ state: "hidden" });
  for (let i = 0; i < 100 && screenReads === before; i++) await new Promise((done) => setTimeout(done, 20));
  assert.equal(screenReads, before + 1, "and goes on");
  assert.deepEqual(errors, []);
});

test("UI library: shows the picture of the device", async () => {
  await openLibrary();
  await page.waitForFunction(() => {
    const canvas = document.getElementById("library-canvas") as HTMLCanvasElement;
    return canvas.width === 4 && canvas.getContext("2d")!.getImageData(0, 0, 1, 1).data.join() === "255,0,0,255";
  });
});

test("UI library: opens again after loading the page, and another item closes it", async () => {
  library.active = true;
  await page.reload();
  await page.locator("#ui-library:visible").waitFor();
  assert.ok(await page.locator("#system-list").isVisible());
  await button("螢幕").click();
  await sent('{"active":false}');
  await field("亮度").waitFor();
  assert.equal(await page.locator("#ui-library").isVisible(), false);
});

test("debug: the device shows its speed", async () => {
  await page.getByRole("button", { name: "除錯" }).click();
  const fps = page.getByLabel("FPS", { exact: true }), chart = page.getByLabel("每張畫面的時間");
  assert.equal(await chart.isDisabled(), true, "only together with FPS");
  measured.movement = { pictures: 12, longest: 30000, busy: 20000, draw: 15000, send: 5000, wait: 3500, other: 1500, idle: 0 };
  measured.touch_rate = 60;
  await fps.check();
  await sent('{"monitor":{"fps":true}}');
  await has("#debug-open", "除錯：顯示 FPS 中");
  await has("#debug-touch-rate", "每秒回報 60 次");
  await has("#debug-screen", "可能撕裂：1 / 200 張 (0.5%)");
  await chart.check();
  await sent('{"monitor":{"chart":true}}');
  await has("#debug-frames-summary", "50 fps，每張平均花 20 ms，最慢 30 ms，共 12 張");
  await button("系統").click();
  assert.equal(await fps.isVisible(), true, "it stays open with the rest of the page");
  await fps.uncheck();
  await page.waitForFunction(() => document.getElementById("debug-open")!.textContent === "除錯");
  await page.keyboard.press("Escape");
  assert.equal(await fps.isVisible(), false);
  assert.deepEqual(errors, []);
});

test("debug: the results are only asked for while something is measured", async () => {
  await page.getByRole("button", { name: "除錯" }).click();
  await page.waitForTimeout(200);
  const before = debugReads;
  await page.waitForTimeout(1500);
  assert.equal(debugReads, before);
  assert.equal(await page.locator("#debug-screen").isVisible(), false);
  await page.getByLabel("FPS", { exact: true }).check();
  await page.waitForTimeout(1500);
  assert.ok(debugReads >= before + 2);
});

test("debug: drawing all the time is a choice of its own", async () => {
  await page.getByRole("button", { name: "除錯" }).click();
  const redraw = page.getByLabel("持續重畫整個畫面");
  await page.getByLabel("FPS", { exact: true }).check();
  await has("#debug-drawing", "沒有在繪製");
  assert.equal(await redraw.isChecked(), false);
  measured.pictures = 44;
  await redraw.check();
  await sent('{"redraw":true}');
  await has("#debug-drawing", "正在繪製，最近 1 秒畫了 44 張");
  await has("#debug-open", "除錯：持續重畫中");
  await page.getByLabel("FPS", { exact: true }).uncheck();
  assert.equal(await redraw.isChecked(), true, "also without the FPS");
  assert.deepEqual(errors, []);
});

test("debug: the picture of the test waits while the device measures", async () => {
  await show("knob");
  const note = page.locator("#dial-area .paused-note"), picture = () => page.locator("#dial").innerHTML();
  assert.equal(await note.isVisible(), false);
  await page.getByRole("button", { name: "除錯" }).click();
  await page.getByLabel("FPS", { exact: true }).check();
  await has("#dial-area", "預覽已暫停");
  const before = await picture();
  state.position += 5;
  await new Promise((done) => setTimeout(done, 1300));
  assert.equal(await picture(), before);
  await page.getByLabel("FPS", { exact: true }).uncheck();
  await note.waitFor({ state: "hidden" });
  for (let i = 0; i < 50 && await picture() === before; i++) await new Promise((done) => setTimeout(done, 20));
  assert.notEqual(await picture(), before, "and goes on");
  assert.deepEqual(errors, []);
});

test("debug: records the speed and exports it", async () => {
  await page.getByRole("button", { name: "除錯" }).click();
  assert.equal(await page.locator("#debug-record-save").isVisible(), false);
  await page.getByRole("button", { name: "錄製 30 秒" }).click();
  await sent('{"record":30}');
  await has("#debug-record-state", "錄製中，剩 30 秒。請操作裝置。");
  await page.getByRole("button", { name: "停止錄製" }).click();
  const [file] = await Promise.all([page.waitForEvent("download"), page.getByRole("button", { name: "匯出錄製結果" }).click()]);
  assert.match(file.suggestedFilename(), /^knobremote-performance-\d{8}-\d{6}\.json$/);
  assert.equal(readFileSync(await file.path(), "utf8"), '{"rows":[]}');
});

test("debug: copies the picture of the device", async () => {
  await page.context().grantPermissions(["clipboard-read", "clipboard-write"]);
  await page.getByRole("button", { name: "除錯" }).click();
  await page.getByRole("button", { name: "複製裝置畫面" }).click();
  await has("#debug-copy-state", "已複製");
  const copied = await page.evaluate(async () => {
    const [item] = await navigator.clipboard.read(), picture = await createImageBitmap(await item.getType("image/png"));
    const canvas = document.createElement("canvas"), context = canvas.getContext("2d")!;
    context.drawImage(picture, 0, 0);
    return [picture.width, picture.height, ...context.getImageData(0, 0, 1, 1).data];
  });
  assert.deepEqual(copied, [4, 2, 255, 0, 0, 255]);
});

test("debug: without HTTPS, the picture can be copied by hand", async () => {
  await page.evaluate(() => Object.defineProperty(window, "isSecureContext", { value: false }));
  await page.getByRole("button", { name: "除錯" }).click();
  await page.getByRole("button", { name: "複製裝置畫面" }).click();
  await has("#debug-copy-state", "按右鍵，選「複製圖片」");
  const [file] = await Promise.all([page.waitForEvent("download"), page.getByRole("button", { name: "下載 PNG" }).click()]);
  assert.match(file.suggestedFilename(), /^knobremote-screen-\d{8}-\d{6}\.png$/);
  assert.deepEqual(errors, []);
});
