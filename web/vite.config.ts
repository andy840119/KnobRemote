import { defineConfig } from "vite";
import { viteSingleFile } from "vite-plugin-singlefile";

// The device serves one file, and ESPHome compiles it into the firmware on computers without Node.
// So everything goes into one HTML file, which is committed.
export default defineConfig({
  plugins: [viteSingleFile()],
  build: {
    target: "es2022",
    outDir: "../components/knob_remote/web",
    emptyOutDir: true,
  },
  server: {
    fs: { allow: [".."] },  // the icons are next to the firmware
    // The simulator by default. For a real device: KNOB_REMOTE_URL=http://<address> npm run dev
    proxy: { "/api": { target: process.env.KNOB_REMOTE_URL ?? "http://localhost:8080", changeOrigin: true } },
  },
});
