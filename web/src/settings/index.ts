// The settings page of a KnobRemote device. Layout: spec/web/.
import { language, t, useLanguage } from "../common/i18n";
import { DEMO } from "../common/demo";
import { $, find, h, laterWhenSeen } from "../common/dom";
import { hideTests, setupTests, showTests } from "../hardware-test";
import { closeLibrary, isLibraryActive, openLibrary } from "../ui-library";
import { MAX_CONFIG_BYTES, readConfig, readStatus, sendConfig, showShade } from "./api";
import { drawBattery } from "./battery";
import { batteryError, controlError, ERRORS, firstError, itemError, overlapping, shadeError, stepsError, validHostName } from "./checks";
import { missingInConfig } from "./glyphs";
import { startDrag, startItemDrag } from "./drag";
import { example } from "./example";
import { changed, hueField, selectField } from "./fields";
import { homeView, openPage } from "./home";
import { mainControl } from "./model";
import { infoTree, infoView } from "./info";
import { panelsView, tree } from "./page";
import { drawInfoCard, drawPanel, titleOf } from "./preview";
import { drawShadePreview, shadeRows, shadeView } from "./shade";
import { drawSteps, selectStep } from "./steps";
import "./style.css";
import { admin, control, isDirty, page, panel, shadeItem, store } from "./store";
import { complete, systemView } from "./system";

const applyButton = () => $<HTMLButtonElement>("apply");
const setStatus = (text: string) => { $("status").textContent = text; };
const TABS = { home: "Home", shade: t("shade.title"), system: t("system.title") };
const APPLYING = t("apply.applying");

// ---------------------------------------------------------------- Drawing

function drawPreview() {
  const p = page()!, pan = panel(), info = store.view.pageTab === "info";
  const notes: HTMLElement[] = [], c = info ? undefined : control(), code = c && controlError(c);
  if (c && code) notes.push(h("p.message.error", {}, `${titleOf(c)}${t("common.colon")}${ERRORS[code] ?? code}`));
  if (info) {
    const picture = drawInfoCard(p), own = p.info_own, error = (own && controlError(own)) || p.info_items?.map(itemError).find(Boolean);
    picture.addEventListener("pointerdown", (event) => startItemDrag(event as PointerEvent, p));
    $("preview").replaceChildren(picture);
    if (error) notes.push(h("p.message.error", {}, ERRORS[error] ?? error));
    if (p.info_items) notes.push(h("p.muted.small", {}, t("info_card.drag_description")));
  } else if (!pan) {
    $("preview").replaceChildren(h("p.message.error", {}, ERRORS.no_panel));
  } else {
    const picture = drawPanel(p, pan), bad = overlapping(pan);
    picture.addEventListener("pointerdown", (event) => startDrag(event as PointerEvent, pan));
    $("preview").replaceChildren(picture);
    if (bad.size) notes.push(h("p.message", {}, t("panel.overlapping_controls") + pan.controls.filter((x) => bad.has(x.id)).map(titleOf).join(t("common.list_separator")) + t("panel.can_still_apply")));
    if (!pan.controls.length) notes.push(h("p.message", {}, t("panel.no_controls")));
    else if (!mainControl(pan)) notes.push(h("p.message", {}, t("panel.only_read_only")));
    else notes.push(h("p.muted.small", {}, t("panel.drag_description") +
      (store.config.system.ux === "knob" ? t("panel.turn_switches") : t("panel.turn_adjusts"))));
  }
  $("notes").replaceChildren(...notes);
}

function refresh() {
  find("tree")?.replaceChildren(...(store.view.pageTab === "info" ? infoTree() : tree()).flat(3).filter((x) => x) as HTMLElement[]);
  if (store.view.tab === "shade") {
    find("shade-list")?.replaceChildren(...shadeRows());
    drawShadePreview();
  } else if (find("preview")) drawPreview();
  drawBattery();
  const steps = find("timer-steps");
  if (steps) drawSteps(steps);
  const missing = missingInConfig(store.config);
  $("missing").hidden = !missing.length;
  $("missing").textContent = t("apply.missing_characters") + missing.map((m) => `${m.characters.join(" ")} (${m.where})`).join(t("common.list_separator"));
  const dirty = isDirty(), refused = store.deviceErrors.length > 0 && !firstError() && !store.config.shade.some(shadeError);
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
  if (store.view.tab === "page" && !page()) store.view = { tab: "home" };
  const { view } = store, p = view.tab === "page" ? page() : undefined;
  const tool = view.tab === "system" ? view.system : undefined;
  if (p) {
    $("title").replaceChildren(h("button", { onclick: () => { store.view = { tab: "home" }; render(); } }, "‹ Home"), p.name);
    $("tabs").replaceChildren(tabButton("Info card", view.pageTab === "info", () => { view.pageTab = "info"; }),
      tabButton("Control panels", view.pageTab === "panels", () => { view.pageTab = "panels"; }));
  } else {
    $("title").textContent = "KnobRemote";
    $("tabs").replaceChildren(...(Object.keys(TABS) as (keyof typeof TABS)[]).map((tab) => tabButton(TABS[tab], view.tab === tab, () => { store.view = { tab }; })));
  }
  $("main").replaceChildren(p ? view.pageTab === "info" ? infoView() : panelsView()
    : view.tab === "home" ? homeView() : view.tab === "shade" ? shadeView() : systemView());
  // First what ends, because only one of them can have the screen of the device
  if (tool !== "test") hideTests();
  if (tool !== "library") closeLibrary();
  if (tool === "test") showTests();
  if (tool === "library") openLibrary();
  followShade();
  const plain = view.tab !== "home" && view.tab !== "page";
  $("bubble").hidden = plain;
  if (plain) toggleTheme(false);
  $("theme").replaceChildren(h("h2", {}, t("theme.title")), h("div", {},
    selectField(t("theme.mode"), store.config.theme.light ? "light" : "dark", [["dark", t("theme.dark")], ["light", t("theme.light")]], (value) => { store.config.theme.light = value === "light"; changed(); }),
    p ? hueField(t("theme.this_page"), p, t("theme.same_as_all_pages"))
      : [hueField(t("theme.all_pages"), store.config.theme), hueField("Home", { get hue() { return store.config.theme.home_hue ?? -1; }, set hue(hue) { store.config.theme.home_hue = hue; } }),
        h("p.muted.small", {}, t("theme.home_description"))]));
  refresh();
}

function toggleTheme(open: boolean) {
  $("theme").hidden = !open;
  $("bubble").setAttribute("aria-expanded", String(open));
}

// ---------------------------------------------------------------- Device

async function apply() {
  const error = firstError(), { name } = store.config.system;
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
  if (error) {
    openPage(error.page, error.panel, error.control, error.item);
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
    $("link").textContent = store.device.connected ? t("connection.home_assistant") : t("connection.no_home_assistant");
  } catch {
    store.device.connected = false;
    $("link").textContent = t("common.disconnected");
  }
  $("link").classList.toggle("on", store.device.connected);
  laterWhenSeen(pollStatus, 5000);  // a tab that someone forgot does not keep the device awake
}

export async function startSettings() {
  admin.render = render;
  admin.refresh = refresh;
  setupTests();
  applyButton().onclick = apply;
  $("bubble").onclick = () => toggleTheme(Boolean($("theme").hidden));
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
