// Opens the built page in a browser, with a device that only exists here, and uses every test.
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { createServer } from "node:http";
import type { AddressInfo } from "node:net";
import { after, before, beforeEach, test } from "node:test";
import { isDeepStrictEqual } from "node:util";
import { type Browser, chromium, type Page } from "playwright";
import type { Command, Debug, Measured } from "../src/debug/api";
import type { Custom, State, Tab, Vibrations } from "../src/hardware-test/api";
import type { Command as LibraryCommand, Library } from "../src/ui-library/api";

const PAGE = new URL("../../components/knob_remote/web/index.html", import.meta.url);
const newState = (): State => ({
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

const newLibrary = (): Library => ({
  active: false, brightness: 100, ring: "level", middle: "value", button: "text", view: "overlay", ux: "normal", check: false, hue: 45, level: 60, on: false,
  text: "亮度", icon: "lightbulb",
  screen: { width: 4, height: 2, swapped: true, picture: 1 }, events: [[1, 1000, "turn", "right", 2], [2, 2000, "tap", "item", 1]],
});
const newDebug = (): Debug => ({ screen: { width: 4, height: 2, swapped: true }, monitor: { fps: false, chart: false, cpu: false }, redraw: false, recording: "none" });

const newMeasured = (): Measured => ({ pictures: 0, refresh: 16600, tearing: { pictures: 200, torn: 1 } });

let state = newState(), library = newLibrary(), measured = newMeasured(), debugReads = 0, debug = newDebug(), commands: string[] = [], screenReads = 0;
const errors: string[] = [];
let browser: Browser, page: Page;
const server = createServer((request, answer) => {
  if (request.url === "/") {
    answer.setHeader("Content-Type", "text/html");
    answer.end(readFileSync(PAGE));
  } else if (request.url === "/api/test" && request.method === "GET") {
    answer.end(JSON.stringify(state));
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
      if (body.startsWith("show ")) state.tab = body.slice(5) as Tab;
      if (body.startsWith("motor_set ")) Object.assign(state.motor!, JSON.parse(body.slice(10)));
      answer.end();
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
  await page.locator("#panel").getByRole("button", { name, exact: true }).click();
  await sent(command);
}
async function show(tab: Tab) {
  await page.click(`#tabs [data-key=${tab}]`);
  await page.locator(`#tabs [data-key=${tab}][aria-selected=true]`).waitFor();
  assert.deepEqual(await page.locator("[data-tab]:visible").evaluateAll((parts) => parts.map((part) => (part as HTMLElement).dataset.tab)), [tab]);
  assert.deepEqual(errors, []);
}
const has = (selector: string, text: string) => page.locator(selector, { hasText: text }).first().waitFor({ timeout: 5000 });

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
  await saved({ short: 7, long: 14 });
  await page.getByLabel("長震動", { exact: true }).selectOption("點一下");
  await saved({ short: 7, long: 128 });
  assert.ok(commands.every((command) => command.startsWith("motor_set ")), "choosing does not vibrate");
});

/** The device has these vibrations now */
async function saved(part: Partial<Vibrations>) {
  const now = () => Object.fromEntries(Object.keys(part).map((key) => [key, state.motor![key as keyof Vibrations]]));
  for (let i = 0; i < 100 && !isDeepStrictEqual(now(), part); i++) await new Promise((done) => setTimeout(done, 20));
  assert.deepEqual(now(), part);
}
const custom = (n: number) => page.getByRole("group", { name: `自訂 ${n}` });
const step = (n: number) => page.getByRole("group", { name: `第 ${n} 段` });
const click = (name: string) => page.locator("#panel").getByRole("button", { name, exact: true }).click();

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
  await saved({ customs: [first, second] });
  assert.equal(commands.at(-1), "motor_play 129", "everything is saved before it plays");

  // The used one cannot be deleted, and it moves up when the first one is deleted
  await page.getByLabel("短震動", { exact: true }).selectOption("輕點");
  assert.ok(await page.getByRole("button", { name: "使用中，不能刪除" }).isDisabled());
  await custom(1).getByRole("button", { name: "編輯" }).click();
  await click("刪除這組");
  await saved({ short: 128, customs: [second] });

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
  await saved({ customs: [{ name: "點一下", brake: "manual", steps: [[100, 10], [-100, 9]] }] });
  await page.getByLabel("煞車").selectOption("normal");
  await saved({ customs: [{ name: "點一下", brake: "normal", steps: [[100, 10], [0, 9]] }] });
  // A new one swings once and back, at the frequency of the motor
  await custom(1).getByRole("button", { name: "收起" }).click();
  await click("加一組");
  await saved({ customs: [state.motor!.customs[0], { name: "", brake: "manual", steps: [[100, 6], [-100, 5]] }] });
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
  await saved({ short: 1, long: 14, customs });
  assert.ok(!commands.some((command) => command.startsWith("motor_set ")), "a wrong file changes nothing");

  await choose(content.replace('"linear"', '"rotating"').replace('"short": 1,', '"short": 128,').replace("點一下", "別塊板子"));
  await has("#file-message", "已匯入 1 組自訂震動。這個檔案是在轉子馬達上做的");
  await saved({ short: 128, customs: [{ ...customs[0], name: "別塊板子" }] });
  await click("復原匯入");
  await saved({ short: 1, customs });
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
  await page.click("#parts [data-key=library]");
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
  await page.getByLabel("色相", { exact: true }).fill("200");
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
  await page.getByRole("button", { name: "Debug" }).click();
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

test("UI library: opens again after loading the page, and the test closes it", async () => {
  library.active = true;
  await page.reload();
  await page.locator("#ui-library:visible").waitFor();
  await page.click("#parts [data-key=test]");
  await sent('{"active":false}');
  await page.locator("#hardware-test:visible").waitFor();
  assert.equal(await page.locator("#ui-library").isVisible(), false);
});

test("debug: the device shows its speed", async () => {
  await page.getByRole("button", { name: "Debug" }).click();
  const fps = page.getByLabel("FPS", { exact: true }), chart = page.getByLabel("每張畫面的時間");
  assert.equal(await chart.isDisabled(), true, "only together with FPS");
  measured.movement = { pictures: 12, longest: 30000, busy: 20000, draw: 15000, send: 5000, wait: 3500, other: 1500, idle: 0 };
  measured.touch_rate = 60;
  await fps.check();
  await sent('{"monitor":{"fps":true}}');
  await has("#debug-open", "Debug：顯示 FPS 中");
  await has("#debug-touch-rate", "每秒回報 60 次");
  await has("#debug-screen", "可能撕裂：1 / 200 張 (0.5%)");
  await chart.check();
  await sent('{"monitor":{"chart":true}}');
  await has("#debug-frames-summary", "50 fps，每張平均花 20 ms，最慢 30 ms，共 12 張");
  await page.click("#tabs [data-key=touch]");
  assert.equal(await fps.isVisible(), true, "it stays open with the rest of the page");
  await fps.uncheck();
  await page.waitForFunction(() => document.getElementById("debug-open")!.textContent === "Debug");
  await page.keyboard.press("Escape");
  assert.equal(await fps.isVisible(), false);
  assert.deepEqual(errors, []);
});

test("debug: the results are only asked for while something is measured", async () => {
  await page.getByRole("button", { name: "Debug" }).click();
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
  await page.getByRole("button", { name: "Debug" }).click();
  const redraw = page.getByLabel("持續重畫整個畫面");
  await page.getByLabel("FPS", { exact: true }).check();
  await has("#debug-drawing", "沒有在繪製");
  assert.equal(await redraw.isChecked(), false);
  measured.pictures = 44;
  await redraw.check();
  await sent('{"redraw":true}');
  await has("#debug-drawing", "正在繪製，最近 1 秒畫了 44 張");
  await has("#debug-open", "Debug：持續重畫中");
  await page.getByLabel("FPS", { exact: true }).uncheck();
  assert.equal(await redraw.isChecked(), true, "also without the FPS");
  assert.deepEqual(errors, []);
});

test("debug: the picture of the test waits while the device measures", async () => {
  const note = page.locator("#dial-area .paused-note"), picture = () => page.locator("#dial").innerHTML();
  assert.equal(await note.isVisible(), false);
  await page.getByRole("button", { name: "Debug" }).click();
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
  await page.getByRole("button", { name: "Debug" }).click();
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
  await page.getByRole("button", { name: "Debug" }).click();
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
  await page.getByRole("button", { name: "Debug" }).click();
  await page.getByRole("button", { name: "複製裝置畫面" }).click();
  await has("#debug-copy-state", "按右鍵，選「複製圖片」");
  const [file] = await Promise.all([page.waitForEvent("download"), page.getByRole("button", { name: "下載 PNG" }).click()]);
  assert.match(file.suggestedFilename(), /^knobremote-screen-\d{8}-\d{6}\.png$/);
  assert.deepEqual(errors, []);
});
