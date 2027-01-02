// The file with the vibrations of a knob, see knobs/JC3636F318/vibration.md
import { t } from "../../common/i18n";
import type { Brake, Custom, Motor, MotorType, Vibrations } from "../api";

/** As in the firmware, motor.h. The name has to fit in 31 bytes, 3 for each Chinese character. */
export const CUSTOM = 128, MAX_EFFECT = 123, MAX_CUSTOMS = 8, MAX_STEPS = 8, MAX_MS = 500, MAX_NAME = 10;
const FORMAT = "knobremote-vibration", VERSION = 1;
const BRAKES: Brake[] = ["off", "normal", "strong", "manual"];
const TYPES: MotorType[] = ["linear", "rotating"];

/** The kind of motor is only a note for the reader: another one needs other vibrations */
export function writeFile(vibrations: Vibrations, { type, result, hz }: Motor) {
  const motor = { type, ...(type === "linear" && result === "linear" && { hz: Math.round((hz[0] + hz[1]) / 2) }) };
  return JSON.stringify({ format: FORMAT, version: VERSION, motor, ...vibrations }, null, 2) + "\n";
}

const isWhole = (value: unknown, min: number, max: number): value is number => Number.isInteger(value) && (value as number) >= min && (value as number) <= max;

function readCustom(item: Partial<Custom> | null): Custom | null {
  const { name, brake, steps } = item ?? {};
  if (typeof name !== "string" || name.length > MAX_NAME || !brake || !BRAKES.includes(brake)) return null;
  if (!Array.isArray(steps) || !isWhole(steps.length, 1, MAX_STEPS)) return null;
  if (!steps.every((step) => Array.isArray(step) && isWhole(step[0], -100, 100) && isWhole(step[1], 1, MAX_MS))) return null;
  return { name, brake, steps: steps.map(([strength, ms]) => [strength, ms]) };
}

/** The content, or why it cannot be used */
export function readFile(text: string): { motor: MotorType; vibrations: Vibrations } | string {
  let file;
  try {
    file = JSON.parse(text);
  } catch {
    return t("hardware_test.vibration.file.not_json");
  }
  if (file?.format !== FORMAT) return t("hardware_test.vibration.file.other_format");
  if (file.version !== VERSION) return t("hardware_test.vibration.file.other_version");
  if (!TYPES.includes(file.motor?.type)) return t("hardware_test.vibration.file.bad_motor");
  if (!Array.isArray(file.customs) || file.customs.length > MAX_CUSTOMS) return t("hardware_test.vibration.file.too_many", { count: MAX_CUSTOMS });
  const customs: Custom[] = [];
  for (const item of file.customs) {
    const custom = readCustom(item);
    if (!custom) return t("hardware_test.vibration.file.bad_custom", { number: customs.length + 1 });
    customs.push(custom);
  }
  const exists = (effect: unknown) => isWhole(effect, 1, MAX_EFFECT) || isWhole(effect, CUSTOM, CUSTOM + customs.length - 1);
  if (!exists(file.short) || !exists(file.long)) return t("hardware_test.vibration.file.bad_choice");
  return { motor: file.motor.type, vibrations: { short: file.short, long: file.long, customs } };
}
