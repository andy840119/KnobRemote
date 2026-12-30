// What the tests share: the newest state, the message below the screen, and drawing again
import { t } from "../common/i18n";
import { sendCommand, type State } from "./api";

export const page: { state: State | null; message: string; redraw: () => void } = {
  state: null,
  message: "",
  redraw: () => {},  // set by index.ts
};

/** Buttons use this, so that a lost connection is shown and not ignored */
export const send = (command: string) => sendCommand(command).catch(() => {
  page.message = t("common.disconnected");
  page.redraw();
});
