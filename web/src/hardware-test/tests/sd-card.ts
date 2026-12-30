import { t } from "../../common/i18n";
import type { SdCard, SdError } from "../api";
import { $ } from "../../common/dom";
import { middleText } from "../../common/drawing";
import { send } from "../page";
import type { Test } from "./test";

/** On the screen of the device, and what to do about it */
const ERRORS: Record<SdError, [short: string, help: string]> = {
  no_card: [t("hardware_test.sd_card.no_card"), t("hardware_test.sd_card.no_card_description")],
  card: [t("hardware_test.sd_card.card_error"), t("hardware_test.sd_card.card_error_description")],
  format: [t("hardware_test.sd_card.format_unsupported"), t("hardware_test.sd_card.format_unsupported_description")],
  write: [t("hardware_test.sd_card.write_failed"), t("hardware_test.sd_card.write_failed_description")],
  read: [t("hardware_test.sd_card.read_failed"), t("hardware_test.sd_card.read_failed_description")],
  content: [t("hardware_test.sd_card.different"), t("hardware_test.sd_card.different_description")],
  remove: [t("hardware_test.sd_card.delete_failed"), t("hardware_test.sd_card.delete_failed_description")],
};

function shortText({ state, error }: SdCard) {
  if (state === "failed" && error) return ERRORS[error][0];
  return state === "testing" ? t("hardware_test.sd_card.testing") : state === "passed" ? t("hardware_test.sd_card.ok") : t("hardware_test.sd_card.use_web_page");
}

function longText({ state, error, mb }: SdCard) {
  if (state === "failed" && error) return ERRORS[error][1];
  if (state === "testing") return t("hardware_test.sd_card.testing_description");
  if (state !== "passed") return "";
  return t("hardware_test.sd_card.ok_description") + (mb ? t("hardware_test.sd_card.size", { size: (mb / 1000).toFixed(1) }) : "");
}

export const sdCard: Test = {
  name: t("hardware_test.sd_card.title"),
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
