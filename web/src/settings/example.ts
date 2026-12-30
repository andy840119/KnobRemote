// Settings for trying the page without a device
import { type Config, EMPTY, newTimer } from "./model";

export const example = (): Config => ({ ...EMPTY(), shade: [{ id: "s1", type: "brightness" }, { ...newTimer("s2", 300), name: "泡麵", icon: "noodles", hue: 30 },
  newTimer("s3"), { id: "s4", type: "settings" }] });
