import { t } from "../../common/i18n";
import { $ } from "../../common/dom";
import { middleText } from "../../common/drawing";
import { send } from "../page";
import type { Test } from "./test";

export const speaker: Test = {
  name: t("hardware_test.speaker.title"),
  picture: (s) => [s.sound === "playing" && middleText(t("hardware_test.speaker.playing"))],
  setup() {
    $("sound").onclick = () => send("sound");
  },
  draw(s) {
    $<HTMLButtonElement>("sound").disabled = s.sound === "playing";
    $("sound-message").textContent = s.sound === "failed" ? t("hardware_test.speaker.failed") : "";
  },
};
