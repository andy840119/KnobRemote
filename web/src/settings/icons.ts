// The icons that the fonts of the device have
import icons from "../../../components/knob_remote/icons.json";
import shadeIcons from "../../../components/knob_remote/shade-icons.json";

const paths = (table: Record<string, { path: string }>): Partial<Record<string, string>> => Object.fromEntries(Object.entries(table).map(([name, { path }]) => [name, path]));
export const ICONS = paths(icons);
/** The ones that are large enough for the pull-down shade */
export const SHADE_ICONS = paths(shadeIcons);
