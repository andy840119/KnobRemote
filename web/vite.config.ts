import * as mdi from "@mdi/js";
import { readFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { defineConfig, type Plugin } from "vite";
import { viteSingleFile } from "vite-plugin-singlefile";

/** `virtual:icons`: only the shapes that are named in the icon lists of the firmware. The version is that of the font in knobs/common/ui.yaml. */
function icons(): Plugin {
  const shapes = mdi as Record<string, string>;
  const shape = (name: string) => {
    const path = shapes["mdi" + name.replace(/(^|-)(\w)/g, (_, __, letter: string) => letter.toUpperCase())];
    if (!path) throw new Error(`Material Design Icons has no ${name}`);
    return [name, path];
  };
  return {
    name: "icons",
    resolveId: (id) => (id === "virtual:icons" ? "\0icons" : null),
    load(id) {
      if (id !== "\0icons") return null;
      const list = (file: string) => {
        const path = fileURLToPath(new URL(`../components/knob_remote/${file}`, import.meta.url));
        this.addWatchFile(path);
        return JSON.stringify(Object.fromEntries(JSON.parse(readFileSync(path, "utf8")).map(shape)));
      };
      return `export const ICONS = ${list("icons.json")};\nexport const SHADE_ICONS = ${list("shade-icons.json")};`;
    },
  };
}

// The device serves one file, and ESPHome compiles it into the firmware on computers without Node.
// So everything goes into one HTML file, which is committed.
export default defineConfig({
  plugins: [icons(), viteSingleFile()],
  build: {
    target: "es2022",
    outDir: "../components/knob_remote/web",
    emptyOutDir: true,
  },
  server: {
    // The simulator by default. For a real device: KNOB_REMOTE_URL=http://<address> npm run dev
    proxy: { "/api": { target: process.env.KNOB_REMOTE_URL ?? "http://localhost:8080", changeOrigin: true } },
  },
});
