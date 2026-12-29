// Moving controls in the preview
import { $, find } from "../common/dom";
import type { Panel } from "./model";
import { BACK, distance } from "./model";
import { admin, control, store } from "./store";

/** Select with a click. Then drag the control to move it, or its ends to change the width. */
export function startDrag(event: PointerEvent, pan: Panel) {
  const target = event.target as SVGElement;
  const id = target.closest<SVGElement>("[data-id]")?.dataset.id;
  const end = Number(target.dataset.end || 0);
  if (!end && id !== store.view.control) {
    store.view.control = id || null;
    admin.render();
    return;
  }
  const c = control();
  if (!c || c.layout.type !== "border") return;
  event.preventDefault();
  const angleAt = (e: PointerEvent) => {
    const box = $("preview").firstElementChild!.getBoundingClientRect();
    return (Math.atan2(e.clientX - box.left - box.width / 2, box.top + box.height / 2 - e.clientY) * 180) / Math.PI;
  };
  const wrap = (a: number) => ((a % 360) + 360) % 360;
  const start = angleAt(event), { angle, width } = c.layout;
  const fixed = angle - (end * width) / 2; // the end that stays
  // Edges of the neighbours, to snap to
  const edges = [...pan.controls.filter((o) => o !== c && o.layout.type === "border").map((o) => o.layout), BACK]
    .flatMap((l) => [l.angle - l.width / 2, l.angle + l.width / 2]);
  const snap = (a: number) => { const edge = edges.find((e) => distance(e, a) < 4); return edge ?? Math.round(a / 5) * 5; };
  const move = (e: PointerEvent) => {
    if (end) {
      const edge = snap(angleAt(e)); // measured from the fixed end, in the direction of this end
      const size = wrap(end * (edge - fixed));
      if (size >= 10 && size <= 300) c.layout = { ...c.layout, width: size, angle: wrap(fixed + (end * size) / 2) };
    } else {
      const moved = angle + angleAt(e) - start, left = snap(moved - width / 2), right = snap(moved + width / 2);
      const nearEdge = edges.some((x) => distance(x, right) < 0.01) && !edges.some((x) => distance(x, left) < 0.01);
      c.layout = { ...c.layout, angle: wrap(nearEdge ? right - width / 2 : left + width / 2) };
    }
    admin.refresh();
    for (const key of ["angle", "width"] as const) {
      const input = find<HTMLInputElement>(`layout-${key}`);
      if (input) input.value = String(c.layout[key]);
    }
  };
  const stop = () => { window.removeEventListener("pointermove", move); window.removeEventListener("pointerup", stop); };
  window.addEventListener("pointermove", move);
  window.addEventListener("pointerup", stop);
}
