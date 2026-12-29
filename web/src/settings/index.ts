// The settings page of a KnobRemote device. Layout: spec/web/.
import { language, t, useLanguage } from "../common/i18n";
import { DEMO } from "../common/demo";
import { $, find, h } from "../common/dom";
import { hideTests, setupTests, showTests } from "../hardware-test";
import { closeLibrary, isLibraryActive, openLibrary } from "../ui-library";
import { MAX_CONFIG_BYTES, readConfig, readStatus, sendConfig } from "./api";
import { controlError, ERRORS, firstError, itemError, overlapping, validHostName } from "./checks";
import { missingInConfig } from "./glyphs";
import { startDrag, startItemDrag } from "./drag";
import { example } from "./example";
import { changed, hueField, selectField } from "./fields";
import { homeView, openPage } from "./home";
import { mainControl } from "./model";
import { infoTree, infoView } from "./info";
import { panelsView, tree } from "./page";
import { drawInfoCard, drawPanel, titleOf } from "./preview";
import "./style.css";
import { admin, control, isDirty, page, panel, store } from "./store";
import { complete, systemView } from "./system";

const applyButton = () => $<HTMLButtonElement>("apply");
const setStatus = (text: string) => { $("status").textContent = text; };
const TABS = { home: "Home", system: "System", test: t("測試"), library: "UI library" };
const APPLYING = t("正在套用…");

// ---------------------------------------------------------------- Drawing

function drawPreview() {
  const p = page()!, pan = panel(), info = store.view.pageTab === "info";
  const notes: HTMLElement[] = [], c = info ? undefined : control(), code = c && controlError(c);
  if (c && code) notes.push(h("p.message.error", {}, `${titleOf(c)}${t("：")}${ERRORS[code] ?? code}`));
  if (info) {
    const picture = drawInfoCard(p), own = p.info_own, error = (own && controlError(own)) || p.info_items?.map(itemError).find(Boolean);
    picture.addEventListener("pointerdown", (event) => startItemDrag(event as PointerEvent, p));
    $("preview").replaceChildren(picture);
    if (error) notes.push(h("p.message.error", {}, ERRORS[error] ?? error));
    if (p.info_items) notes.push(h("p.muted.small", {}, t("點選後可以拖曳移動，拖曳四個角改變大小。數值是示範，裝置會顯示 HA 的狀態。")));
  } else if (!pan) {
    $("preview").replaceChildren(h("p.message.error", {}, ERRORS.no_panel));
  } else {
    const picture = drawPanel(p, pan), bad = overlapping(pan);
    picture.addEventListener("pointerdown", (event) => startDrag(event as PointerEvent, pan));
    $("preview").replaceChildren(picture);
    if (bad.size) notes.push(h("p.message", {}, t("位置重疊：") + pan.controls.filter((x) => bad.has(x.id)).map(titleOf).join(t("、")) + t("。仍然可以套用。")));
    if (!pan.controls.length) notes.push(h("p.message", {}, t("這個 panel 沒有 control，轉旋鈕不會有作用。")));
    else if (!mainControl(pan)) notes.push(h("p.message", {}, t("這個 panel 只有唯讀的 control，直接轉旋鈕不會有作用。")));
    else notes.push(h("p.muted.small", {}, t("點選後可以拖曳移動，拖曳兩端改變寬度。") +
      (store.config.system.ux === "knob" ? t("直接轉旋鈕時，依清單的順序切換 control。") : t("直接轉旋鈕時，調整清單裡第 1 個可以操作的 control。"))));
  }
  $("notes").replaceChildren(...notes);
}

function refresh() {
  find("tree")?.replaceChildren(...(store.view.pageTab === "info" ? infoTree() : tree()).flat(3).filter((x) => x) as HTMLElement[]);
  if (find("preview")) drawPreview();
  const missing = missingInConfig(store.config);
  $("missing").hidden = !missing.length;
  $("missing").textContent = t("裝置的字型沒有這些字，會顯示不出來：") + missing.map((m) => `${m.characters.join(" ")} (${m.where})`).join(t("、"));
  const dirty = isDirty(), refused = store.deviceErrors.length > 0 && !firstError();
  applyButton().disabled = !dirty;
  setStatus(refused ? t("裝置沒有接受設定：") + store.deviceErrors.map((e) => ERRORS[e.code] ?? e.code).join(t("、"))
    : dirty ? t("有未套用的修改") : t("設定和裝置相同"));
}

const tabButton = (name: string, active: boolean, open: () => void) =>
  h("button", { "aria-current": String(active), onclick: () => { open(); render(); } }, name);

function render() {
  if (store.view.tab === "page" && !page()) store.view = { tab: "home" };
  const { view } = store, p = view.tab === "page" ? page() : undefined;
  if (p) {
    $("title").replaceChildren(h("button", { onclick: () => { store.view = { tab: "home" }; render(); } }, "‹ Home"), p.name);
    $("tabs").replaceChildren(tabButton("Info card", view.pageTab === "info", () => { view.pageTab = "info"; }),
      tabButton("Control panels", view.pageTab === "panels", () => { view.pageTab = "panels"; }));
  } else {
    $("title").textContent = "KnobRemote";
    $("tabs").replaceChildren(...(Object.keys(TABS) as (keyof typeof TABS)[]).filter((tab) => tab !== "library" || !DEMO)
      .map((tab) => tabButton(TABS[tab], view.tab === tab, () => { store.view = { tab }; })));
  }
  $("main").replaceChildren(...(p ? [view.pageTab === "info" ? infoView() : panelsView()]
    : view.tab === "home" ? [homeView()] : view.tab === "system" ? [systemView()] : []));
  // First what ends, because only one of them can have the screen of the device
  if (view.tab !== "test") hideTests();
  if (view.tab !== "library") closeLibrary();
  if (view.tab === "test") showTests();
  if (view.tab === "library") openLibrary();
  const plain = view.tab !== "home" && view.tab !== "page";
  $("bubble").hidden = plain;
  if (plain) toggleTheme(false);
  $("theme").replaceChildren(h("h2", {}, "Theme"), h("div", {},
    selectField(t("深淺色"), store.config.theme.light ? "light" : "dark", [["dark", t("深色")], ["light", t("淺色")]], (value) => { store.config.theme.light = value === "light"; changed(); }),
    p ? hueField(t("這個 page"), p, t("跟隨所有 page"))
      : [hueField(t("所有 page"), store.config.theme), hueField("Home", { get hue() { return store.config.theme.home_hue ?? -1; }, set hue(hue) { store.config.theme.home_hue = hue; } }),
        h("p.muted.small", {}, t("Home 的配色用在下方的 page 刻度，和還沒有 page 時的畫面。"))]));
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
    store.view = { tab: "system" };
    render();
    setStatus(t("還有需要修正的地方，沒有送出"));
    return;
  }
  if (error) {
    openPage(error.page, error.panel, error.control, error.item);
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
    if (!store.deviceErrors.length) store.saved = body;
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
  const changes = (["brightness", "night_brightness", "sound"] as const).filter((key) => store.device[key] !== undefined && store.device[key] !== old.system[key]);
  if (!changes.length || $("status").textContent === APPLYING) return;
  for (const key of changes) {
    if (config[key] === old.system[key]) config[key] = store.device[key];
    old.system[key] = store.device[key];
  }
  store.saved = JSON.stringify(old);
  if (store.view.tab === "system") render(); else refresh();
}

async function pollStatus() {
  try {
    const first = !store.device.name;
    store.device = await readStatus();
    takeFromDevice();
    if (first && store.view.tab === "system") render();  // now it is known what the device has
    $("link").textContent = store.device.connected ? t("已連上 Home Assistant") : t("還沒連上 Home Assistant");
  } catch {
    store.device.connected = false;
    $("link").textContent = t("連不上裝置");
  }
  $("link").classList.toggle("on", store.device.connected);
  setTimeout(pollStatus, 5000);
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
