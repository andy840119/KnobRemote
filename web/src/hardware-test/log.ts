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
const DIRECTIONS: Record<Direction, string> = { left: t("左"), right: t("右"), up: t("上"), down: t("下") };

/** One line of the log. The device only sends keys and numbers. */
function describe([, , kind, detail, value]: DeviceEvent): string {
  const pin = page.state?.lines[value]?.pin, direction = DIRECTIONS[detail as Direction];
  const texts: Record<string, () => string> = {
    reset: () => t("── 重新計數 ──"),
    line: () => t`訊號  GPIO${pin} ${detail === "low" ? t("↓ 低") : t("↑ 高")}`,
    step: () => t`旋鈕  往${value > 0 ? t("右") : t("左")} ${Math.abs(value)} 格`,
    touch: () => (detail === "down" ? t("觸控  碰到螢幕") : t("觸控  離開螢幕")),
    tap: () => t("手勢  短碰"),
    hold: () => t("手勢  按住"),
    hold_release: () => t("手勢  按住後放開"),
    swipe: () => t`手勢  往${direction}滑`,
    press_swipe: () => t`手勢  按住往${direction}滑`,
    vibrate: () => t`震動  ${detail === "long" ? t("長") : t("短")}`,
    sound: () => t("聲音  播放測試音"),
    lost: () => t("訊號太多，有一部分沒有記錄到"),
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
