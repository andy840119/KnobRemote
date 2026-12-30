// Time zones as rules, because the device has no list of them

/** Month, week (5: the last one), weekday (0: Sunday), and seconds after midnight */
type Change = [month: number, week: number, weekday: number, seconds: number];
export interface TimeZone {
  id: string;
  /** Seconds to the west of UTC, as in POSIX */
  standard: number;
  /** Only with summer time */
  summer?: number;
  start?: Change;
  end?: Change;
}

/** Seconds to the east of UTC */
function offsetAt(format: Intl.DateTimeFormat, time: number) {
  const part = Object.fromEntries(format.formatToParts(time).map(({ type, value }) => [type, Number(value)]));
  return (Date.UTC(part.year, part.month - 1, part.day, part.hour % 24, part.minute, part.second) - Math.floor(time / 1000) * 1000) / 1000;
}

/** The rules that this zone follows in this year */
export function findTimeZone(id: string, year = new Date().getFullYear()): TimeZone {
  const format = new Intl.DateTimeFormat("en-US", { timeZone: id, hourCycle: "h23", year: "numeric", month: "numeric", day: "numeric", hour: "numeric", minute: "numeric", second: "numeric" });
  const DAY = 86400000, changes: { before: number; after: number; rule: Change }[] = [];
  for (let day = Date.UTC(year, 0, 1); day < Date.UTC(year + 1, 0, 1); day += DAY) {
    const before = offsetAt(format, day), after = offsetAt(format, day + DAY);
    if (before === after) continue;
    let low = day, high = day + DAY;  // the change is after low, and not after high
    while (high - low > 1000) {
      const middle = Math.floor((low + high) / 2000) * 1000;
      if (offsetAt(format, middle) === before) low = middle; else high = middle;
    }
    const local = new Date(high + before * 1000), date = local.getUTCDate();
    const days = new Date(Date.UTC(year, local.getUTCMonth() + 1, 0)).getUTCDate();
    changes.push({ before, after, rule: [local.getUTCMonth() + 1, date + 7 > days ? 5 : Math.ceil(date / 7), local.getUTCDay(),
      local.getUTCHours() * 3600 + local.getUTCMinutes() * 60 + local.getUTCSeconds()] });
  }
  const start = changes.find(({ before, after }) => after > before), end = changes.find(({ before, after }) => after < before);
  if (changes.length !== 2 || !start || !end) return { id, standard: -offsetAt(format, Date.UTC(year, 11, 31)) };
  return { id, standard: -start.before, summer: -start.after, start: start.rule, end: end.rule };
}
