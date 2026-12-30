// Copies the picture on the device, to show it to someone
import { t } from "../common/i18n";
import { $, h, saveFile } from "../common/dom";
import { loadScreen } from "../common/screen";
import type { Screen } from "./api";

async function takePicture(screen: Screen): Promise<Blob> {
  const canvas = document.createElement("canvas");
  await loadScreen(canvas, screen);
  return new Promise((done, fail) => canvas.toBlob((blob) => (blob ? done(blob) : fail(new Error("No picture"))), "image/png"));
}

export const timeName = () => new Date(Date.now() - new Date().getTimezoneOffset() * 60000).toISOString().slice(0, 19).replace(/[-:]/g, "").replace("T", "-");

/** The newest picture, to copy it by hand or to save it */
let shown = "";
function show(picture: Blob) {
  URL.revokeObjectURL(shown);
  shown = URL.createObjectURL(picture);
  $("debug-picture").replaceChildren(
    h("img", { src: shown, alt: t("common.device_screen") }),
    h("div.actions", {}, h("button", { onclick: () => saveFile(`knobremote-screen-${timeName()}.png`, picture) }, t("debug.copy.download"))));
  $("debug-picture").hidden = false;
}

/** Browsers only let pages with HTTPS or on localhost copy a picture, and the device has neither */
const canCopy = () => window.isSecureContext && !!navigator.clipboard?.write && typeof ClipboardItem !== "undefined";

export async function copyScreen(screen: Screen) {
  const state = $("debug-copy-state");
  state.textContent = t("debug.copy.reading");
  try {
    const picture = takePicture(screen);
    // At once with the promise: after waiting, it would not belong to the click any more
    const copied = canCopy() ? navigator.clipboard.write([new ClipboardItem({ "image/png": picture })]).then(() => true, () => false) : false;
    show(await picture);
    state.textContent = await copied ? t("debug.copy.copied") : t("debug.copy.copy_by_hand");
  } catch {
    state.textContent = t("debug.copy.failed");
  }
}
