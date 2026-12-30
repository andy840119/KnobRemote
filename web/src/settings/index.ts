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
const TABS = { shade: t("shade.title"), system: "System" };
const APPLYING = t("apply.applying");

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
  $("missing").textContent = t("apply.missing_characters") + missing.map((m) => `${m.characters.join(" ")} (${m.where})`).join(t("common.list_separator"));
  const dirty = isDirty(), refused = store.deviceErrors.length > 0 && !store.config.shade.some(shadeError);
  applyButton().disabled = !dirty;
  setStatus(refused ? t("apply.refused") + store.deviceErrors.map((e) => ERRORS[e.code] ?? e.code).join(t("common.list_separator"))
    : dirty ? t("apply.changed") : t("apply.unchanged"));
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
  const tool = view.tab === "system" ? view.system : undefined;
  $("tabs").replaceChildren(...(Object.keys(TABS) as (keyof typeof TABS)[]).map((tab) => tabButton(TABS[tab], view.tab === tab, () => { store.view = { tab }; })));
  $("main").replaceChildren(view.tab === "shade" ? shadeView() : systemView());
  // First what ends, because only one of them can have the screen of the device
  if (tool !== "test") hideTests();
  if (tool !== "library") closeLibrary();
  if (tool === "test") showTests();
  if (tool === "library") openLibrary();
  followShade();
  refresh();
}

// ---------------------------------------------------------------- Device

async function apply() {
  const { name } = store.config.system;
  if (name && !validHostName(name)) {
    store.view = { tab: "system", system: "name" };
    render();
    setStatus(t("apply.has_errors"));
    return;
  }
  if (batteryError()) {
    store.view = { tab: "system", system: "battery" };
    render();
    setStatus(t("apply.has_errors"));
    return;
  }
  const badItem = store.config.shade.find(shadeError);
  if (badItem) {
    store.view = { tab: "shade", shade: badItem.id };
    render();
    setStatus(t("apply.has_errors"));
    return;
  }
  const badStep = stepsError();
  if (badStep) {
    store.view = { tab: "system", system: "timer" };
    selectStep(badStep.index);
    render();
    setStatus(t("apply.has_errors"));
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
    if (!isDirty()) setStatus(DEMO ? t("apply.applied_demo") : t("apply.applied"));
  } catch {
    refresh();
    setStatus(t("apply.disconnected"));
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
    if (first) render();  // now it is known what the device has
    $("link").textContent = t("connection.connected");
    $("link").classList.add("on");
  } catch {
    $("link").textContent = t("common.disconnected");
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
    $("main").textContent = t("connection.settings_unreadable");
    applyButton().disabled = true;
  }
  if (DEMO) $("link").textContent = t("connection.demo");
  else {
    pollStatus();
    // Another page may have opened the preview
    if (await isLibraryActive()) { store.view = { tab: "system", system: "library" }; render(); }
  }
}
