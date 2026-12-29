import { h, saveFile } from "../common/dom";
import { changed, field, selectField } from "./fields";
import { closeDialog, dialog } from "./lists";
import { EMPTY } from "./model";
import { admin, store } from "./store";

export function systemView() {
  const s = store.config.system;
  const file: HTMLInputElement = h("input", { type: "file", accept: ".json", hidden: true, onchange: async () => {
    try {
      const next = JSON.parse(await file.files![0].text());
      if (!Array.isArray(next.pages)) throw new Error();
      store.config = { ...EMPTY(), ...next };
      admin.render();
    } catch { dialog("這個檔案不是 KnobRemote 的備份", h("div.actions", {}, h("button", { onclick: closeDialog }, "關閉"))); }
  } }) as HTMLInputElement;
  return h("div.narrow.card", {}, h("h3", {}, "操作"),
    selectField("操作模式", s.ux, [["normal", "Normal UX：看著螢幕點選"], ["knob", "Knob UX：在任意位置操作"]], (v) => { s.ux = v; changed(); }),
    h("h3", {}, "螢幕"),
    field("亮度", h("input", { type: "range", min: 5, max: 100, step: 5, value: s.brightness, oninput: (e: Event) => { s.brightness = Number((e.target as HTMLInputElement).value); changed(); } })),
    selectField("關閉螢幕", String(s.screen_timeout), [["15", "15 秒後"], ["30", "30 秒後"], ["60", "1 分鐘後"], ["300", "5 分鐘後"], ["0", "不關閉"]], (v) => { s.screen_timeout = Number(v); changed(); }),
    store.device.vibration && [h("h3", {}, "回饋"), h("label.check", {}, h("input", { type: "checkbox", checked: s.vibration, onchange: (e: Event) => { s.vibration = (e.target as HTMLInputElement).checked; changed(); } }), "震動")],
    h("h3", {}, "備份"), file,
    h("button", { onclick: () => saveFile("knobremote.json", new Blob([JSON.stringify(store.config, null, 2)], { type: "application/json" })) }, "匯出"), h("button", { onclick: () => file.click() }, "匯入"));
}
