/** The shapes of the icons by name. vite.config.ts takes them from Material Design Icons. */
declare module "virtual:icons" {
  /** The ones in components/knob_remote/icons.json */
  export const ICONS: Partial<Record<string, string>>;
  /** The ones in shade-icons.json: the fonts of the device have them in the sizes of the pull-down shade */
  export const SHADE_ICONS: Partial<Record<string, string>>;
}
