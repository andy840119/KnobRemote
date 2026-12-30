// Settings for trying the page without a device
import { type Config, EMPTY } from "./model";

export const example = (): Config => ({ ...EMPTY(), shade: [{ id: "s1", type: "brightness" }, { id: "s2", type: "screen_off" }, { id: "s3", type: "settings" }] });
