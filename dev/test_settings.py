"""Tests what the web page has under System, with the helpers of test_simulator.py.

    python dev/test_settings.py <path of the compiled program> [folder for screenshots]
"""

import asyncio
import datetime
import json
import subprocess
import sys

from test_simulator import ENV, flick, main, tap, turn, web

def settings(system=None, theme=None):
    return {
        "version": 1,
        "system": {"ux": "normal", "brightness": 80, "screen_timeout": 0, "vibration": True, **(system or {})},
        "theme": theme or {}, "pages": [],
    }


async def run(program, shots):
    failures = []

    def check(name, got, want):
        ok = got == want
        print("ok  " if ok else "FAIL", name, "" if ok else f"\n     got  {got}\n     want {want}", flush=True)
        if not ok:
            failures.append(name)

    async def shot(name, wait=0.7):
        await asyncio.sleep(wait)
        if shots:
            subprocess.run(["import", "-window", "root", "-crop", "360x360+0+0", "+repage", str(shots / f"{name}.png")], env=ENV, check=True)

    # ---- System
    for name, bad in {"name_invalid": {"name": "Knob 1"}, "battery_invalid": {"battery_empty": 4000, "battery_full": 3500}}.items():
        status, body = await web("/api/config", settings(bad))
        check(f"refused: {name}", (status, json.loads(body)["errors"]), (422, [{"where": "", "code": name}]))
    now = datetime.datetime.now(datetime.UTC)
    at = lambda hours: (now + datetime.timedelta(hours=hours)).strftime("%H:%M")
    zone = {"id": "Asia/Taipei", "standard": -8 * 3600}
    night = {"night": True, "night_from": at(7), "night_to": at(9), "night_brightness": 15, "time_zone": zone, "language": "en"}
    check("night, time zone and language", (await web("/api/config", settings(night)))[0], 200)
    await flick(0, 100)
    await shot("settings-shade-night")
    await tap(180, 180)
    await turn(2)
    await shot("settings-brightness-night")
    await tap(180, 330)
    await flick(0, -100)
    saved = json.loads((await web("/api/config"))[1])["system"]
    check("only the brightness of the night changes", (saved["brightness"], saved["night_brightness"] > 15), (80, True))
    status = json.loads((await web("/api/status"))[1])
    check("what the device has", (status["has_battery"], status["use_adc_battery_calculator"], status["speaker"], bool(status["built"])), (True, True, True, True))

    # ---- Battery: the simulator has 3.87 V
    check("the battery", (status["battery_state"], status["battery_mv"], status["battery_percent"]), ("battery", 3870, 60))
    await web("/api/config", settings({"battery_empty": 3850, "battery_full": 4180}))
    await asyncio.sleep(1.2)
    check("the highest and lowest voltage so far", [json.loads((await web("/api/status"))[1])[f"battery_{end}_mv"] for end in ("lowest", "highest")], [3870, 3870])
    check("with a range of its own", json.loads((await web("/api/status"))[1])["battery_percent"], 1)
    await flick(0, 100)
    await shot("settings-shade-battery-low")
    await flick(0, -100)
    await web("/api/config", settings())
    await asyncio.sleep(1.2)
    status = json.loads((await web("/api/status"))[1])
    check("without it, the range of the YAML", [status[f"battery_{name}"] for name in ("percent", "default_empty_mv", "default_full_mv")], [60, 3300, 4180])

    # ---- Light theme
    check("light theme", (await web("/api/config", settings({"language": "zh-CN"}, {"light": True})))[0], 200)
    await shot("settings-light-home")
    await flick(0, 100)
    await shot("settings-light-shade")
    await tap(180, 180)
    await shot("settings-light-brightness")
    await tap(180, 330)
    await turn(1, 0.08)
    await asyncio.sleep(0.5)
    await tap(180, 180)
    await turn(6)
    await shot("settings-light-timer")
    await tap(180, 330)
    await turn(1)
    await asyncio.sleep(0.5)
    await tap(180, 180)
    await shot("settings-light-menu")
    await tap(180, 330)
    await flick(0, -100)
    await web("/api/config", settings())
    return failures


if __name__ == "__main__":
    sys.exit(asyncio.run(main(run, lambda config: config["system"]["ux"] == "normal")))
