// The icons that the fonts of the device have in the sizes of the pull-down shade
import icons from "../../../components/knob_remote/shade-icons.json";

export const SHADE_ICONS: Partial<Record<string, string>> = Object.fromEntries(Object.entries(icons).map(([name, { path }]) => [name, path]));
