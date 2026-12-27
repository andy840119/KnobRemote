import { $ } from "../../common/dom";
import { middleText } from "../../common/drawing";
import { send } from "../page";
import type { Test } from "./test";

export const speaker: Test = {
  name: "喇叭",
  picture: (s) => [s.sound === "playing" && middleText("播放中")],
  setup() {
    $("sound").onclick = () => send("sound");
  },
  draw(s) {
    $<HTMLButtonElement>("sound").disabled = s.sound === "playing";
    $("sound-message").textContent = s.sound === "failed" ? "測試音沒有播放完成，請看裝置的 log。" : "";
  },
};
