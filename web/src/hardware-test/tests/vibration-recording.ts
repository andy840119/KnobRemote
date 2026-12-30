// Shows how long the motor really moves, from what the microphones hear
import { t } from "../../common/i18n";
import type { Recording } from "../api";
import { $, h, svg } from "../../common/dom";

const MAX_RESULTS = 4;
/** The motor counts as moving until it is this quiet, compared with its strongest swing */
const QUIET = 0.2;
const WIDTH = 400, HEIGHT = 70, SHOWN_MS = 120, BEFORE_MS = 10;

let name = "", waiting = false;
/** The device has started, so its next result is the new one */
let started = false;

export function record(newName: string) {
  name = newName;
  waiting = true;
  started = false;
}

export interface Move { start: number; ms: number }

/** Where the vibration starts, and how long it lasts. Null when it is not louder than the noise around it. */
export function findMove(samples: number[], rate: number): Move | null {
  const peak = Math.max(...samples.map(Math.abs));
  const at = samples.findIndex((sample) => Math.abs(sample) === peak);
  // The motor swings with at least 80 Hz, so a longer gap means that it was quiet
  const gap = Math.round(rate / 80);
  const isLoud = (i: number) => Math.abs(samples[i]) > peak * QUIET;
  let start = at, end = at;
  for (let i = at; i >= 0 && start - i <= gap; i--) if (isLoud(i)) start = i;
  for (let i = at; i < samples.length && i - end <= gap; i++) if (isLoud(i)) end = i;
  if (!peak || start === 0 || end - start > samples.length / 2) return null;
  return { start, ms: ((end - start + 1) * 1000) / rate };
}

function chart(samples: number[], rate: number, { start, ms }: Move) {
  const first = Math.max(0, start - Math.round((BEFORE_MS * rate) / 1000)), count = Math.round((SHOWN_MS * rate) / 1000);
  const x = (i: number) => ((i - first) / count) * WIDTH;
  const points = samples.slice(first, first + count).map((sample, i) => `${x(first + i).toFixed(1)},${(HEIGHT / 2 - (sample / 100) * (HEIGHT / 2 - 2)).toFixed(1)}`);
  return svg("svg", { class: "wave", viewBox: `0 0 ${WIDTH} ${HEIGHT}`, role: "img", "aria-label": t("hardware_test.vibration.record.chart", { ms: SHOWN_MS }) },
    svg("rect", { x: x(start), y: 0, width: ((ms * rate) / 1000 / count) * WIDTH, height: HEIGHT }),
    svg("polyline", { points: points.join(" ") }));
}

function show({ samples = [], rate = 1, loudness = 0 }: Recording, hz: number) {
  const move = findMove(samples, rate);
  if (!move) {
    $("record-message").textContent = t("hardware_test.vibration.record.unclear");
    return;
  }
  $("record-message").textContent = "";
  const ms = Math.round(move.ms);
  const duration = hz ? t("hardware_test.vibration.record.duration_swings", { ms, count: Math.max(1, Math.round((move.ms * hz) / 1000)) })
    : t("hardware_test.vibration.record.duration", { ms });
  $("recordings").prepend(h("div.recording", {}, h("strong", {}, name), ` ${duration}`,
    h("span.muted.small", {}, `　${t("hardware_test.vibration.record.loudness", { level: (20 * Math.log10(Math.max(loudness, 1) / 1e6)).toFixed(0) })}`), chart(samples, rate, move)));
  while ($("recordings").children.length > MAX_RESULTS) $("recordings").lastElementChild!.remove();
}

export function drawRecording(recording: Recording | undefined, hz: number) {
  $("recording").hidden = !recording;
  if (!recording) return;
  const { state } = recording;
  $<HTMLButtonElement>("record").disabled = state === "recording";
  if (state === "recording") {
    started = true;
    $("record-message").textContent = t("hardware_test.vibration.record.recording");
  } else if (waiting && started) {
    waiting = false;
    if (state === "done") show(recording, hz);
    else $("record-message").textContent = t("hardware_test.vibration.record.no_sound");
  }
}
