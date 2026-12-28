// Chooses what the device shows about its own speed, see Monitor in components/knob_remote/monitor.h
import { $, h, saveFile } from "../common/dom";
import { type Command, type Library, type Monitor, type Movement, readRecording } from "./api";

const SHOWN: Record<keyof Monitor, string> = { fps: "FPS", chart: "每張畫面的時間", cpu: "CPU 使用率" };
const PARTS = { draw: "繪製", send: "傳送到螢幕", wait: "等螢幕更新", other: "其他" };
type Part = keyof typeof PARTS;

const RECORD_S = 30;
let recordingSince = 0;  // 0: not recording

const input = (key: string) => $<HTMLInputElement>(`library-monitor-${key}`);
const ms = (us: number) => (us / 1000).toFixed(us < 10000 ? 1 : 0);
const busy = (movement: Movement) => movement.draw + movement.send + movement.wait + movement.other;

async function saveRecording() {
  try {
    const time = new Date(Date.now() - new Date().getTimezoneOffset() * 60000).toISOString().slice(0, 19).replace(/[-:]/g, "").replace("T", "-");
    saveFile(`knobremote-performance-${time}.json`, await readRecording(), "application/json");
  } catch {
    $("library-record-state").textContent = "沒有收到錄製結果，請再試一次。";
  }
}

export function buildFrames(send: (command: Command) => void) {
  return h("div", { id: "library-monitor" },
    h("h3", {}, "在裝置上顯示效能"),
    Object.entries(SHOWN).map(([key, name]) => h("label.check", {},
      h("input", { type: "checkbox", id: `library-monitor-${key}`, onchange: () => send({ monitor: { [key]: input(key).checked } }) }), name)),
    h("p.muted.small", { id: "library-monitor-note" }, "勾選 FPS 後，裝置會一直重畫整個畫面，測出最快能到幾 fps。平常只重畫有變化的地方。"),
    h("p.muted.small", { id: "library-monitor-missing" }, "這塊板子沒有提供。"),
    h("div", { id: "library-frames" },
      h("p.muted.small", {}, "圖表在裝置畫面的下半部，被蓋住的地方一樣能操作。一條是一張畫面，越高越慢，從左邊開始畫，到底後再從左邊蓋過去。兩條虛線是 60 和 30 fps，白點是你的操作，灰色直線是停下來後的第一張。白色數字是圖表裡的平均，灰色是最慢，單位是 ms；slow 是慢於 30 fps 的張數，KB 是平均每張傳送的資料。下面是最近一秒的平均："),
      h("ul", { id: "library-frames-legend" }, Object.entries(PARTS).map(([part, name]) =>
        h("li", {}, h(`i.part-${part}`, {}), name, " ", h("span.muted", { id: `library-frames-${part}` })))),
      h("p.small", { id: "library-frames-summary" })),
    h("p.small", { id: "library-touch-rate" }),
    h("p.muted.small", { id: "library-cpu-note" }, h("i.cpu-0", {}), "核心 0（Wi-Fi 等） ", h("i.cpu-1", {}), "核心 1（畫面）"),
    h("div.actions", {},
      h("button", { id: "library-record", onclick: () => send({ record: recordingSince ? 0 : RECORD_S }) }),
      h("button", { id: "library-record-save", onclick: saveRecording }, "匯出錄製結果")),
    h("p.muted.small", { id: "library-record-state", role: "status" }));
}

export function updateFrames({ monitor, movement, recording, screen, touch_rate: touchRate }: Library) {
  for (const key of Object.keys(SHOWN) as (keyof Monitor)[]) {
    input(key).checked = monitor[key];
    input(key).disabled = !screen || (key !== "fps" && !monitor.fps);
  }
  $("library-monitor-missing").hidden = !!screen;
  $("library-frames").hidden = !monitor.chart;
  $("library-cpu-note").hidden = !monitor.cpu;
  for (const part of Object.keys(PARTS) as Part[])
    $(`library-frames-${part}`).textContent = movement ? `${ms(movement[part])} ms` : "";
  $("library-frames-summary").textContent = movement
    ? `${Math.round(1e6 / (busy(movement) + movement.idle))} fps，每張平均花 ${ms(busy(movement))} ms，最慢 ${ms(movement.longest)} ms，共 ${movement.pictures} 張`
    : "測量中。";

  $("library-touch-rate").hidden = !monitor.fps;
  $("library-touch-rate").textContent = touchRate ? `觸控：上次滑動時，每秒回報 ${touchRate} 次` : "觸控：在裝置上滑動一下，這裡會顯示每秒回報幾次";

  if (recording !== "running") recordingSince = 0;
  else recordingSince ||= Date.now();
  $<HTMLButtonElement>("library-record").disabled = !screen;
  $("library-record").textContent = recordingSince ? "停止錄製" : `錄製 ${RECORD_S} 秒`;
  $("library-record-save").hidden = recording !== "done";
  const left = Math.max(0, Math.ceil(RECORD_S - (Date.now() - recordingSince) / 1000));
  $("library-record-state").textContent = {
    none: "記下每張畫面的時間、CPU 使用率和你的操作。沒有勾選 FPS 也能錄，錄到的是平常使用的速度。",
    running: `錄製中，剩 ${left} 秒。請操作裝置。`,
    done: "錄製完成。結果留在裝置上，直到下一次錄製或重新開機。",
    failed: "裝置的記憶體不夠，無法錄製。",
  }[recording];
}
