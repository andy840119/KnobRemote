import { t } from "../common/i18n";
import type { DeviceEvent, Direction } from "./api";
import { page } from "./page";

/** Without `us` and `kind`: a remark of this page */
interface Entry {
  us?: number;
  kind?: string;
  text: string;
}

const MAX_ENTRIES = 2000;
const entries: Entry[] = [];
const DIRECTIONS: Record<Direction, string> = { left: t("common.left"), right: t("common.right"), up: t("common.up"), down: t("common.down") };

/** One line of the log. The device only sends keys and numbers. */
function describe([, , kind, detail, value]: DeviceEvent): string {
  const pin = page.state?.lines[value]?.pin, direction = DIRECTIONS[detail as Direction];
  const texts: Record<string, () => string> = {
    reset: () => t("hardware_test.log.reset"),
    line: () => t("hardware_test.log.line", { pin, level: detail === "low" ? t("hardware_test.log.low") : t("hardware_test.log.high") }),
    step: () => t("hardware_test.log.step", { direction: value > 0 ? t("common.right") : t("common.left"), count: Math.abs(value) }),
    touch: () => (detail === "down" ? t("hardware_test.log.touch_down") : t("hardware_test.log.touch_up")),
    tap: () => t("hardware_test.log.tap"),
    hold: () => t("hardware_test.log.hold"),
    hold_release: () => t("hardware_test.log.hold_release"),
    swipe: () => t("hardware_test.log.swipe", { direction }),
    press_swipe: () => t("hardware_test.log.press_swipe", { direction }),
    vibrate: () => t("hardware_test.log.vibration", { length: detail === "long" ? t("hardware_test.log.long") : t("hardware_test.log.short") }),
    sound: () => t("hardware_test.log.sound"),
    lost: () => t("hardware_test.log.too_many_signals"),
  };
  return texts[kind]?.() ?? kind;
}

export const remark = (text: string) => entries.push({ text });
export const addEvent = (event: DeviceEvent) => entries.push({ us: event[1], kind: event[2], text: describe(event) });
export const clearLog = () => { entries.length = 0; };
export const trimLog = () => entries.splice(0, entries.length - MAX_ENTRIES);

/** The log as text, with the time since the line before it, because bounces are only a few ms or less apart */
export function logText(kinds?: string[]): string {
  let last: number | undefined;
  return entries.filter(({ kind }) => !kind || !kinds || kinds.includes(kind)).map(({ us, text }) => {
    if (us === undefined) return text;
    const gap = last === undefined ? 0 : ((us - last) >>> 0) / 1000;
    last = us;
    return `${("+" + gap.toFixed(gap < 100 ? 2 : 0)).padStart(9)} ms  ${text}`;
  }).join("\n");
}
