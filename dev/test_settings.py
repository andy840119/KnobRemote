"""Tests the info card and what the web page has under System and Theme, with the helpers of test_simulator.py.

    python dev/test_settings.py <path of the compiled program> [folder for screenshots]
"""

import asyncio
import datetime
import json
import subprocess
import sys

from test_simulator import ENV, FakeHomeAssistant, control, flick, main, press, release, ring, slider, tap, turn, web

LAMP = "light.desk"


def item(id, type, x, y, size, **rest):
    return {"id": id, "type": type, "x": x, "y": y, "size": size, "width": 200, "height": 48, "hue": -1, **rest}


def settings(system=None, theme=None, items=True):
    return {
        "version": 1,
        "system": {"ux": "normal", "brightness": 80, "screen_timeout": 0, "vibration": True, **(system or {})},
        "theme": {"hue": 210, **(theme or {})},
        "pages": [{
            "id": "p1", "name": "書桌", "hue": 45, "info_control": "own",
            "info_own": {**slider("own", "色溫", 0, LAMP, "color_temp", 2200, 6500, 100, "K")},
            "info_items": [
                item("i1", "icon", 80, 120, 56, icon="lightbulb", hue=None),
                item("i2", "text", 220, 120, 24, text="一二三四五六七八九十一二三四", width=130, height=70),
                item("i3", "value", 180, 200, 96, entity=LAMP, attribute="brightness"),
                item("i4", "value", 120, 280, 24, entity="sensor.humidity", hue=200, decimals=0, width=120),
                item("i5", "value", 240, 280, 40, entity="binary_sensor.window", width=90, hue=0),
            ] if items else None,
            "panels": [{"id": "n1", "name": "Panel 1", "controls": [
                slider("c1", "亮度", 0, LAMP, "brightness", 0, 100, 5, "%"),
                control("c2", "switch", "電燈", "lightbulb", entity=LAMP),
                control("c3", "sensor", "濕度", "", 90, 60, entity="sensor.humidity"),
            ]}],
        }],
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

    ha = FakeHomeAssistant()
    ha.states = {
        (LAMP, ""): "on", (LAMP, "brightness"): "166", (LAMP, "color_temp_kelvin"): "4000",
        ("sensor.humidity", ""): "58.24", ("sensor.humidity", "unit_of_measurement"): "%",
        ("binary_sensor.window", ""): "on", ("binary_sensor.window", "device_class"): "window",
    }

    # ---- Info card
    broken = settings()
    broken["pages"][0]["info_items"][2]["entity"] = ""
    status, body = await web("/api/config", broken)
    check("a value without an entity is refused", (status, json.loads(body)["errors"]), (422, [{"where": "i3", "code": "entity_missing"}]))
    check("the settings are accepted", (await web("/api/config", settings()))[0], 200)
    await ha.connect()
    await shot("settings-info-card", 1.2)
    await press(180, 180)
    await asyncio.sleep(0.7)
    await turn(1)
    await asyncio.sleep(0.4)
    await release()
    calls = ha.take()
    check("the control of the info card", calls[-1:], [("light.turn_on", LAMP, {"color_temp_kelvin": "4100"})])
    ha.states[LAMP, ""], ha.states[LAMP, "brightness"] = "off", "None"
    ha.send(LAMP, "brightness")
    ha.send(LAMP)
    await shot("settings-info-card-off")

    # ---- System
    for name, bad in {"name_invalid": {"name": "Knob 1"}, "battery_invalid": {"battery_empty": 4000, "battery_full": 3500}}.items():
        status, body = await web("/api/config", settings(bad))
        check(f"refused: {name}", (status, json.loads(body)["errors"]), (422, [{"where": "", "code": name}]))
    now = datetime.datetime.now(datetime.UTC)
    at = lambda hours: (now + datetime.timedelta(hours=hours)).strftime("%H:%M")
    zone = {"id": "Asia/Taipei", "standard": -8 * 3600}
    night = {"night": True, "night_from": at(7), "night_to": at(9), "night_brightness": 15, "time_zone": zone, "language": "en"}
    check("night, time zone and language", (await web("/api/config", settings(night, {"home_hue": 330}, False)))[0], 200)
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

    # ---- Theme
    ha.states[LAMP, ""], ha.states[LAMP, "brightness"] = "on", "166"
    ha.send(LAMP, "brightness")
    ha.send(LAMP)
    check("light theme", (await web("/api/config", settings({"language": "zh-CN"}, {"light": True}, False)))[0], 200)
    await shot("settings-light-home")
    await flick(0, 100)
    await shot("settings-light-shade")
    await flick(0, -100)
    await tap(180, 180)
    await shot("settings-light-panel")
    await tap(*ring(0))
    await shot("settings-light-slider")
    await tap(180, 330)
    await tap(180, 180)
    await shot("settings-light-switch", 0.4)
    await asyncio.sleep(2)
    check("the switch of the light theme", ha.take()[-1:], [("homeassistant.turn_off", LAMP, {})])
    await web("/api/config", {**settings({}, {"light": True}), "pages": []})
    await shot("settings-light-empty")
    await web("/api/config", settings())
    return failures


if __name__ == "__main__":
    sys.exit(asyncio.run(main(run, lambda config: len(config["pages"]) == 1)))
