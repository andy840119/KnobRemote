// Moving controls in the preview
import { $, find } from "../common/dom";
import { keepInside, closestSize } from "./info";
import type { InfoItem, Page, Panel } from "./model";
import { BACK, distance } from "./model";
import { admin, control, infoItem, store } from "./store";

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

/** The same on an info card: an item, or one of its corners */
export function startItemDrag(event: PointerEvent, p: Page) {
  const target = event.target as SVGElement;
  const id = target.closest<SVGElement>("[data-item]")?.dataset.item, corner = target.dataset.corner?.split(",").map(Number);
  if (id !== store.view.item) {
    store.view.item = id;
    admin.render();
    return;
  }
  const item = infoItem();
  if (!item) return;
  event.preventDefault();
  const scale = 372 / $("preview").firstElementChild!.getBoundingClientRect().width, start: InfoItem = { ...item };
  // The middle of the screen and of the other items
  const others = p.info_items!.filter((other) => other !== item);
  const snap = (value: number, targets: number[]) => targets.find((t) => Math.abs(t - value) < 5) ?? value;
  const move = (e: PointerEvent) => {
    const dx = (e.clientX - event.clientX) * scale, dy = (e.clientY - event.clientY) * scale;
    if (corner && item.type === "icon") {
      item.size = closestSize("icon", start.size + 2 * Math.max(corner[0] * dx, corner[1] * dy));
    } else if (corner) {
      // The corner on the other side stays
      item.width = Math.max(20, start.width + corner[0] * dx);
      item.height = Math.max(20, start.height + corner[1] * dy);
      item.x = start.x + (corner[0] * (item.width - start.width)) / 2;
      item.y = start.y + (corner[1] * (item.height - start.height)) / 2;
    } else {
      item.x = snap(start.x + dx, [180, ...others.map((other) => other.x)]);
      item.y = snap(start.y + dy, [180, ...others.map((other) => other.y)]);
    }
    keepInside(item);
    admin.refresh();
    for (const key of ["x", "y", "width", "height"] as const) {
      const input = find<HTMLInputElement>(`info-${key}`);
      if (input) input.value = String(item[key]);
    }
  };
  const stop = () => {
    window.removeEventListener("pointermove", move);
    window.removeEventListener("pointerup", stop);
    if (corner) admin.render();  // the size can be another one
  };
  window.addEventListener("pointermove", move);
  window.addEventListener("pointerup", stop);
}
