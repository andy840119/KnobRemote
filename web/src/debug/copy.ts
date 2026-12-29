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
    h("img", { src: shown, alt: t("裝置的畫面") }),
    h("div.actions", {}, h("button", { onclick: () => saveFile(`knobremote-screen-${timeName()}.png`, picture) }, t("下載 PNG"))));
  $("debug-picture").hidden = false;
}

/** Browsers only let pages with HTTPS or on localhost copy a picture, and the device has neither */
const canCopy = () => window.isSecureContext && !!navigator.clipboard?.write && typeof ClipboardItem !== "undefined";

export async function copyScreen(screen: Screen) {
  const state = $("debug-copy-state");
  state.textContent = t("正在讀取裝置的畫面…");
  try {
    const picture = takePicture(screen);
    // At once with the promise: after waiting, it would not belong to the click any more
    const copied = canCopy() ? navigator.clipboard.write([new ClipboardItem({ "image/png": picture })]).then(() => true, () => false) : false;
    show(await picture);
    state.textContent = await copied ? t("已複製，可以直接貼上。") : t("請在下面的圖片按右鍵，選「複製圖片」。瀏覽器不允許 http 網頁直接複製圖片。");
  } catch {
    state.textContent = t("沒有收到裝置的畫面，請再試一次。");
  }
}
