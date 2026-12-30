// What the parts of the settings page share: the settings, what is open, and drawing again
import type { DeviceError, Status } from "./api";
import { type Config, EMPTY } from "./model";

/** What is open on the System tab */
export type SystemItem = "operation" | "screen" | "sound" | "battery" | "name" | "backup" | "firmware" | "timer";

interface View {
  tab: "shade" | "system" | "test" | "library";
  /** In the shade: the id of what is selected */
  shade?: string;
  system?: SystemItem;
}

const config: Config = EMPTY();
export const store = {
  config,
  saved: JSON.stringify(config),  // as on the device
  device: { vibration: true, name: "" } as Status,
  deviceErrors: [] as DeviceError[],
  view: { tab: "shade" } as View,
};

export const shadeItem = () => store.config.shade.find((item) => item.id === store.view.shade) ?? store.config.shade[0];
export const isDirty = () => JSON.stringify(store.config) !== store.saved;

/** Set by index.ts */
export const admin = {
  render: () => {},   // everything
  refresh: () => {},  // what follows the settings, without touching the fields that the user is typing in
};
