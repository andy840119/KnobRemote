// The icons that the fonts of the device have
import icons from "../../../components/knob_remote/icons.json";

export const ICONS: Partial<Record<string, string>> = Object.fromEntries(Object.entries(icons).map(([name, { path }]) => [name, path]));
