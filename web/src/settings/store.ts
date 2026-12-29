// What the parts of the settings page share: the settings, what is open, and drawing again
import type { DeviceError, Status } from "./api";
import { type Config, type Control, EMPTY } from "./model";

interface View {
  tab: "home" | "system" | "test" | "library" | "page";
  // Ids, only while a page is open
  page?: string;
  pageTab?: "info" | "panels";
  panel?: string | null;
  control?: string | null;
  /** On the info card: an item, or its own control */
  item?: string;
}

const config: Config = EMPTY();
export const store = {
  config,
  saved: JSON.stringify(config),  // as on the device
  device: { connected: false, vibration: true, name: "" } as Status,
  deviceErrors: [] as DeviceError[],
  view: { tab: "home" } as View,
  /** Copied or cut */
  clipboard: null as Control | null,
};

export const page = () => store.config.pages.find((p) => p.id === store.view.page);
export const panel = () => page()?.panels.find((p) => p.id === store.view.panel);
export const control = () => panel()?.controls.find((c) => c.id === store.view.control);
export const infoItem = () => page()?.info_items?.find((item) => item.id === store.view.item);
export const isDirty = () => JSON.stringify(store.config) !== store.saved;

/** Set by index.ts */
export const admin = {
  render: () => {},   // everything
  refresh: () => {},  // what follows the settings, without touching the fields that the user is typing in
};
