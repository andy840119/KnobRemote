"""Tests the info card and what the web page has under System and Theme, with the helpers of test_simulator.py.

    python dev/test_settings.py <path of the compiled program> [folder for screenshots]
"""

import asyncio
import json
import subprocess
import sys

from test_simulator import ENV, FakeHomeAssistant, control, main, press, release, slider, turn, web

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
    return failures


if __name__ == "__main__":
    sys.exit(asyncio.run(main(run, lambda config: len(config["pages"]) == 1)))
