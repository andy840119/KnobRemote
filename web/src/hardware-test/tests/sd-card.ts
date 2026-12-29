import { t } from "../../common/i18n";
import type { SdCard, SdError } from "../api";
import { $ } from "../../common/dom";
import { middleText } from "../../common/drawing";
import { send } from "../page";
import type { Test } from "./test";

/** On the screen of the device, and what to do about it */
const ERRORS: Record<SdError, [short: string, help: string]> = {
  no_card: [t("找不到卡"), t("找不到 SD 卡。請確認卡有插到底，再測一次。")],
  card: [t("卡片錯誤"), t("SD 卡沒有正常回應。請換一張卡試試看，原因在裝置的 log。")],
  format: [t("格式不支援"), t("找得到卡，但讀不到檔案系統。請用電腦把卡格式化成 FAT32，不支援 exFAT（64 GB 以上的卡通常是 exFAT）。格式化會清除卡上所有的檔案。")],
  write: [t("寫入失敗"), t("無法寫入測試檔案。請確認卡沒有滿，也沒有設成唯讀。")],
  read: [t("讀取失敗"), t("檔案寫進去了，但讀不出來。")],
  content: [t("內容不同"), t("讀出來的內容和寫入的不同。請換一張卡試試看。")],
  remove: [t("刪除失敗"), t("讀寫正常，但測試檔案刪不掉，卡上會留下 knobremote-test.tmp。")],
};

function shortText({ state, error }: SdCard) {
  if (state === "failed" && error) return ERRORS[error][0];
  return state === "testing" ? t("測試中") : state === "passed" ? t("讀寫正常") : t("在網頁上操作");
}

function longText({ state, error, mb }: SdCard) {
  if (state === "failed" && error) return ERRORS[error][1];
  if (state === "testing") return t("測試中，請不要拔出 SD 卡。");
  if (state !== "passed") return "";
  return t("讀寫正常，測試檔案已經刪除。") + (mb ? t`卡片容量約 ${(mb / 1000).toFixed(1)} GB。` : "");
}

export const sdCard: Test = {
  name: t("SD 卡"),
  picture: ({ sd_card: card }) => [card && middleText(shortText(card))],
  setup() {
    $("sd-card-start").onclick = () => send("sd_card");
  },
  draw({ sd_card: card }) {
    if (!card) return;
    $<HTMLButtonElement>("sd-card-start").disabled = card.state === "testing";
    $("sd-card-message").textContent = longText(card);
    $("sd-card-message").classList.toggle("bad", card.state === "failed");
  },
};
