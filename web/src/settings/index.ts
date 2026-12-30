// The settings page of a KnobRemote device. Layout: spec/web/.
import { language, t, useLanguage } from "../common/i18n";
import { DEMO } from "../common/demo";
import { $, find, h } from "../common/dom";
import { hideTests, setupTests, showTests } from "../hardware-test";
import { closeLibrary, isLibraryActive, openLibrary } from "../ui-library";
import { MAX_CONFIG_BYTES, readConfig, readStatus, sendConfig, showShade } from "./api";
import { drawBattery } from "./battery";
import { batteryError, ERRORS, shadeError, stepsError, validHostName } from "./checks";
import { missingInConfig } from "./glyphs";
import { example } from "./example";
import { drawShadePreview, shadeRows, shadeView } from "./shade";
import { drawSteps, selectStep } from "./steps";
import "./style.css";
import { admin, isDirty, shadeItem, store } from "./store";
import { complete, systemView } from "./system";

const applyButton = () => $<HTMLButtonElement>("apply");
const setStatus = (text: string) => { $("status").textContent = text; };
const TABS = { shade: t("下拉欄"), system: "System", test: t("測試"), library: "UI library" };
const APPLYING = t("正在套用…");

// ---------------------------------------------------------------- Drawing

function refresh() {
  if (store.view.tab === "shade") {
    find("shade-list")?.replaceChildren(...shadeRows());
    drawShadePreview();
  }
  drawBattery();
  const steps = find("timer-steps");
  if (steps) drawSteps(steps);
  const missing = missingInConfig(store.config);
  $("missing").hidden = !missing.length;
  $("missing").textContent = t("裝置的字型沒有這些字，會顯示不出來：") + missing.map((m) => `${m.characters.join(" ")} (${m.where})`).join(t("、"));
  const dirty = isDirty(), refused = store.deviceErrors.length > 0 && !store.config.shade.some(shadeError);
  applyButton().disabled = !dirty;
  setStatus(refused ? t("裝置沒有接受設定：") + store.deviceErrors.map((e) => ERRORS[e.code] ?? e.code).join(t("、"))
    : dirty ? t("有未套用的修改") : t("設定和裝置相同"));
}

/** The item that is open on the device, while the tab of the shade is open here */
let onDevice: string | null = null;
function followShade() {
  const item = store.view.tab === "shade" ? shadeItem()?.id ?? "" : null;
  if (item === onDevice || DEMO) return;
  onDevice = item;
  showShade(item);
}

const tabButton = (name: string, active: boolean, open: () => void) =>
  h("button", { "aria-current": String(active), onclick: () => { open(); render(); } }, name);

function render() {
  const { view } = store;
  $("tabs").replaceChildren(...(Object.keys(TABS) as (keyof typeof TABS)[]).filter((tab) => tab !== "library" || !DEMO)
    .map((tab) => tabButton(TABS[tab], view.tab === tab, () => { store.view = { tab }; })));
  $("main").replaceChildren(...(view.tab === "shade" ? [shadeView()] : view.tab === "system" ? [systemView()] : []));
  // First what ends, because only one of them can have the screen of the device
  if (view.tab !== "test") hideTests();
  if (view.tab !== "library") closeLibrary();
  if (view.tab === "test") showTests();
  if (view.tab === "library") openLibrary();
  followShade();
  refresh();
}

// ---------------------------------------------------------------- Device

async function apply() {
  const { name } = store.config.system;
  if (name && !validHostName(name)) {
    store.view = { tab: "system", system: "name" };
    render();
    setStatus(t("還有需要修正的地方，沒有送出"));
    return;
  }
  if (batteryError()) {
    store.view = { tab: "system", system: "battery" };
    render();
    setStatus(t("還有需要修正的地方，沒有送出"));
    return;
  }
  const badItem = store.config.shade.find(shadeError);
  if (badItem) {
    store.view = { tab: "shade", shade: badItem.id };
    render();
    setStatus(t("還有需要修正的地方，沒有送出"));
    return;
  }
  const badStep = stepsError();
  if (badStep) {
    store.view = { tab: "system", system: "timer" };
    selectStep(badStep.index);
    render();
    setStatus(t("還有需要修正的地方，沒有送出"));
    return;
  }
  const body = JSON.stringify(store.config);
  if (new Blob([body]).size > MAX_CONFIG_BYTES) {
    setStatus(ERRORS.too_big!);
    return;
  }
  applyButton().disabled = true;
  setStatus(APPLYING);
  try {
    store.deviceErrors = DEMO ? [] : await sendConfig(body);
    if (!store.deviceErrors.length) {
      store.saved = body;
      if (onDevice !== null) showShade(onDevice);  // new settings close it
    }
    refresh();
    if (!isDirty() && useLanguage(store.config.system.language)) return;
    if (!isDirty()) setStatus(DEMO ? t("已套用（示範，沒有裝置）") : t("已套用"));
  } catch {
    refresh();
    setStatus(t("連不上裝置，設定還沒有套用"));
  }
}

/** What can also be changed on the device. An edit that is not applied yet stays. */
function takeFromDevice() {
  const old = JSON.parse(store.saved), config = store.config.system as unknown as Record<string, unknown>;
  const { device } = store, onDevice: Record<string, unknown> = { brightness: device.brightness, night_brightness: device.night_brightness, volume: device.volume,
    vibration: device.vibration_on, screen_timeout: device.screen_timeout, battery_timeout: device.battery_timeout };
  const changes = Object.keys(onDevice).filter((key) => onDevice[key] !== undefined && onDevice[key] !== old.system[key]);
  if (!changes.length || $("status").textContent === APPLYING) return;
  for (const key of changes) {
    if (config[key] === old.system[key]) config[key] = onDevice[key];
    old.system[key] = onDevice[key];
  }
  store.saved = JSON.stringify(old);
  if (store.view.tab === "system") render(); else refresh();
}

async function pollStatus() {
  try {
    const first = !store.device.name;
    store.device = await readStatus();
    takeFromDevice();
    drawBattery();
    if (first && (store.view.tab === "system" || store.view.tab === "shade")) render();  // now it is known what the device has
    $("link").textContent = t("已連上裝置");
    $("link").classList.add("on");
  } catch {
    $("link").textContent = t("連不上裝置");
    $("link").classList.remove("on");
  }
  setTimeout(pollStatus, 5000);
}

export async function startSettings() {
  admin.render = render;
  admin.refresh = refresh;
  setupTests();
  applyButton().onclick = apply;
  window.addEventListener("beforeunload", (e) => { if (!DEMO && isDirty()) e.preventDefault(); });
  try {
    const loaded = DEMO ? example() : await readConfig();
    store.config = complete(loaded);
    if (DEMO) store.config.system.language = language;
    else if (useLanguage(store.config.system.language)) return;
    store.saved = JSON.stringify(store.config);
    render();
  } catch {
    $("main").textContent = t("讀不到裝置的設定，請重新整理。");
    applyButton().disabled = true;
  }
  if (DEMO) $("link").textContent = t("示範模式，沒有連接裝置");
  else {
    pollStatus();
    // Another page may have opened the preview
    if (await isLibraryActive()) { store.view = { tab: "library" }; render(); }
  }
}
