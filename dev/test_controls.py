"""Tests every type of control in the simulator, with the helpers of test_simulator.py.

    python dev/test_controls.py <path of the compiled program> [folder for screenshots]
"""

import asyncio
import datetime
import json
import subprocess
import sys

from test_simulator import ENV, FakeHomeAssistant, control, drag, flick, main, press, release, ring, slider, tap, turn, web

LAMP, MODE, TEXT = "light.desk", "select.mode", "text.sign"


def settings(ux="normal", immediate=True):
    now = {"immediate": immediate}
    page = lambda id, name, hue, *panels: {"id": id, "name": name, "hue": hue, "info_control": None, "panels": [
        {"id": f"{id}n{i}", "name": f"Panel {i + 1}", "controls": controls} for i, controls in enumerate(panels)]}
    return {
        "version": 1,
        "system": {"ux": ux, "brightness": 80, "screen_timeout": 0, "vibration": True},
        "theme": {"hue": 210},
        "pages": [
            page("p1", "選項", 200, [
                control("s1", "select", "模式", "snowflake", entity=MODE, **now),
                control("s2", "text_select", "看板", "", 0, entity=TEXT, options=["營業中", "休息中", "很長很長很長很長的文字"], **now),
                control("s3", "color", "顏色", "", 90, 60, entity=LAMP, **now),
                control("s4", "select", "風速", "fan", 270, 60, entity="climate.living", source="fan_mode", **now),
                {**slider("s5", "飽和度", 315, LAMP, "saturation", 0, 100, 5, "%", immediate), "layout": {"type": "border", "angle": 315, "width": 30}},
            ], [control("s6", "color", "顏色", "", entity=LAMP, **now)]),
            page("p2", "時間", 145, [
                control("d1", "datetime", "提醒", "", entity="datetime.reminder"),
                control("d2", "date", "日期", "", 0, 100, entity="date.day"),
                control("d3", "time", "鬧鐘", "", 90, 60, entity="input_datetime.alarm"),
                control("d4", "datetime", "提醒", "", 270, 60, entity="datetime.reminder"),
            ]),
            page("p3", "資料", 178, [
                control("r1", "sensor", "濕度", "water-percent", entity="sensor.humidity", decimals=0),
                control("r2", "binary_sensor", "窗戶", "", 0, 80, entity="binary_sensor.window"),
                control("r3", "event", "按鈕", "", 80, 60, entity="event.button"),
                control("r4", "device_tracker", "手機", "", 280, 60, entity="device_tracker.phone"),
                control("r5", "weather", "天氣", "", 230, 40, entity="weather.home"),
                control("r6", "sensor", "洗衣機", "sync", 130, 40, entity="sensor.washer"),
            ], [control("r7", "weather", "天氣", "", entity="weather.home")], [control("r8", "event", "按鈕", "", entity="event.button")]),
        ],
    }


async def run(program, shots):
    failures = []

    def check(name, got, want):
        ok = got == want
        print("ok  " if ok else "FAIL", name, "" if ok else f"\n     got  {got}\n     want {want}", flush=True)
        if not ok:
            failures.append(name)

    async def settle(seconds=0.4):
        await asyncio.sleep(seconds)

    async def shot(name, wait=0.5):
        await settle(wait)
        if shots:
            subprocess.run(["import", "-window", "root", "-crop", "360x360+0+0", "+repage", str(shots / f"{name}.png")], env=ENV, check=True)

    ha = FakeHomeAssistant()
    now = datetime.datetime.now(datetime.UTC)
    ha.states = {
        (LAMP, ""): "on", (LAMP, "hs_color"): "(30.0, 80.0)",
        (MODE, ""): "冷氣", (MODE, "options"): "['關閉', '冷氣', '除濕', \"it's\", '暖氣']",
        (TEXT, ""): "營業中",
        ("climate.living", ""): "cool", ("climate.living", "fan_mode"): "low", ("climate.living", "fan_modes"): "['auto', 'low', 'high']",
        ("datetime.reminder", ""): "2026-12-31T07:45:00+00:00", ("date.day", ""): "2026-12-31", ("input_datetime.alarm", ""): "07:30:00",
        ("sensor.humidity", ""): "58.24", ("sensor.humidity", "unit_of_measurement"): "%", ("sensor.washer", ""): "脫水中",
        ("binary_sensor.window", ""): "off", ("binary_sensor.window", "device_class"): "window",
        ("event.button", ""): (now - datetime.timedelta(minutes=3)).isoformat(), ("event.button", "event_type"): "single_press",
        ("device_tracker.phone", ""): "not_home",
        ("weather.home", ""): "partlycloudy", ("weather.home", "temperature"): "28.4",
    }
    ha.forecast = "0,2,sunny,31,24;1,3,rainy,24.6,21;2,4,lightning-rainy,26,;3,5,cloudy,25,20;"

    broken = settings()
    broken["pages"][0]["panels"][0]["controls"][1]["options"] = []
    broken["pages"][0]["panels"][0]["controls"][3]["entity"] = "light.wrong"
    broken["pages"][2]["panels"][0]["controls"][0]["entity"] = ""
    status, body = await web("/api/config", broken)
    check("bad settings are refused", (status, json.loads(body)["errors"]), (422, [
        {"where": "s2", "code": "options_missing"}, {"where": "s4", "code": "entity_type"}, {"where": "r1", "code": "entity_missing"}]))
    check("every type of control is accepted", (await web("/api/config", settings()))[0], 200)
    await ha.connect()
    await settle(0.8)
    forecasts = [call for call in ha.take()]
    check("one request for the forecast", forecasts, [("weather.get_forecasts", "weather.home", {"type": "daily"})])
    await shot("controls-home-select")

    # ---- Select, Text-select, Color
    await tap(180, 180)
    await shot("controls-panel-select")
    await tap(180, 180)
    await shot("controls-select")
    await turn(1)
    await settle()
    check("a Select sends the option at once", ha.take(), [("select.select_option", MODE, {"option": "除濕"})])
    await turn(9)
    await shot("controls-select-end")
    check("a fast turn ends with the last option", ha.take()[-1:], [("select.select_option", MODE, {"option": "暖氣"})])
    await drag((180, 150), (180, 230), rest=0.2)
    await shot("controls-select-drag", 0)
    await release()
    await settle()
    check("a finger goes to the option before", ha.take(), [("select.select_option", MODE, {"option": "it's"})])
    await tap(180, 180)
    await settle()
    ha.states[MODE, ""] = "關閉"
    ha.send(MODE)
    await tap(*ring(0))
    await turn(2)
    await shot("controls-text-select")
    check("a Text-select sends its texts", ha.take()[-1:], [("text.set_value", TEXT, {"value": "很長很長很長很長的文字"})])
    await tap(180, 180)
    await tap(*ring(270))
    await turn(1)
    await shot("controls-fan-mode")
    check("the fan speed of a climate entity", ha.take(), [("climate.set_fan_mode", "climate.living", {"fan_mode": "high"})])
    await tap(180, 180)
    await tap(*ring(90))
    await turn(9)
    await shot("controls-color")
    check("a Color keeps the saturation", ha.take()[-1:], [("light.turn_on", LAMP, {"hs_color": "[120, 80]"})])
    ha.states[LAMP, "hs_color"] = "(120.0, 80.0)"
    ha.send(LAMP, "hs_color")
    await tap(180, 180)
    await tap(*ring(315))
    await turn(-2)
    await settle()
    check("the saturation keeps the hue", ha.take()[-1:], [("light.turn_on", LAMP, {"hs_color": "[120, 70]"})])
    await tap(180, 180)
    await shot("controls-panel-select-off")
    await flick(-100, 0)
    await shot("controls-panel-color")
    await flick(0, -100)
    await settle()

    # ---- Dates
    await turn(1)
    await shot("controls-home-date")
    await tap(180, 180)
    await shot("controls-panel-date")
    await tap(*ring(0))
    await shot("controls-date")
    await turn(1)
    await turn(-2)
    await shot("controls-date-changed")
    check("a date waits for Apply", ha.take(), [])
    await tap(262, 172)  # the day
    await turn(1)
    await settle()
    check("a tap on a number does not apply", ha.take(), [])
    await tap(180, 240)
    await settle()
    check("a shorter month has its last day", ha.take(), [("date.set_value", "date.day", {"date": "2026-10-31"})])
    await tap(*ring(90))
    await turn(-8)
    await shot("controls-time")
    await tap(180, 326)
    await settle()
    check("Back sends nothing", ha.take(), [])
    await press(180, 180)
    await settle(0.6)
    await shot("controls-datetime")
    await drag((180, 200), (218, 196))  # the finger slides onto the minutes
    await turn(16)
    await release()
    await shot("controls-datetime-held")
    check("after the hold it waits", ha.take(), [])
    await tap(180, 250)
    await settle()
    check("date and time together", ha.take(), [("datetime.set_value", "datetime.reminder", {"datetime": "2026-12-31 07:01:00"})])
    await tap(*ring(180))
    await settle()

    # ---- What can only be read
    await turn(1)
    await shot("controls-home-read-only")
    await tap(180, 180)
    await shot("controls-panel-read-only")
    await tap(180, 180)
    await shot("controls-sensor")
    await turn(2)
    await tap(180, 180)
    await shot("controls-sensor-stays", 0.1)
    await tap(20, 180)
    await tap(*ring(0))
    await shot("controls-binary-sensor")
    ha.states["binary_sensor.window", ""] = "on"
    ha.send("binary_sensor.window")
    await shot("controls-binary-sensor-on")
    await tap(20, 180)
    for name, angle in {"event": 80, "tracker": 280, "text": 130}.items():
        await tap(*ring(angle))
        await shot(f"controls-{name}")
        await tap(180, 20)
    await tap(*ring(230))
    await shot("controls-weather")
    await turn(1)
    await shot("controls-weather-next", 0.8)
    await drag((240, 180), (150, 180), rest=0.2)
    await shot("controls-weather-drag", 0)
    await drag((150, 180), (90, 180), rest=0.2)
    await release()
    await shot("controls-weather-dragged", 0.8)
    await turn(3)
    await shot("controls-weather-end", 0.05)
    await tap(180, 20)
    await turn(1)
    await shot("controls-read-only-turned")
    await flick(-100, 0)
    await shot("controls-panel-weather")
    await flick(-100, 0)
    await shot("controls-panel-event")
    check("reading sends nothing", ha.take(), [])

    # ---- Knob UX, and Apply
    await web("/api/config", settings("knob", immediate=False))
    await settle(0.6)
    ha.take()
    await flick(0, -100)
    await turn(-3)
    await tap(180, 180)
    await tap(300, 300)
    await turn(2)
    await shot("controls-select-apply")
    check("without Immediately-Apply nothing is sent", ha.take(), [])
    await flick(0, -100)
    await settle()
    check("up is Back", ha.take(), [])
    await tap(300, 300)
    await turn(1)
    await tap(300, 300)
    await settle()
    check("a tap applies", ha.take(), [("select.select_option", MODE, {"option": "冷氣"})])
    await turn(2)
    await tap(300, 300)
    await turn(3)
    await shot("controls-color-apply")
    await tap(300, 300)
    await settle()
    check("a colour is applied once", ha.take(), [("light.turn_on", LAMP, {"hs_color": "[150, 80]"})])
    await flick(0, -100)
    await turn(1)
    await tap(180, 180)
    await tap(180, 180)
    await settle()
    # From the month to the day and the hour. The first step comes after 28 px or later, the next ones after 40 px each,
    # so with 100 px there are always two, also on a slow computer.
    await drag((120, 180), (170, 180), (220, 180))
    await release()
    await turn(-1)
    await shot("controls-datetime-knob-ux")
    await tap(60, 180)
    await settle()
    check("a drag chooses the number", ha.take(), [("datetime.set_value", "datetime.reminder", {"datetime": "2026-12-31 06:45:00"})])
    ha.states["datetime.reminder", ""] = "2026-12-31T06:45:00+00:00"
    ha.send("datetime.reminder")
    await press(120, 180)
    await settle(0.7)
    await drag((120, 180), (170, 180))
    await turn(-1)
    await release()
    await tap(60, 180)
    await settle()
    check("also while it is held", ha.take(), [("datetime.set_value", "datetime.reminder", {"datetime": "2026-12-30 06:45:00"})])
    await flick(0, -100)
    await turn(1)
    await tap(180, 180)
    await turn(1)
    await shot("controls-panel-knob-ux")
    await tap(180, 180)
    await settle()
    await tap(180, 180)  # closes it, also on the card
    await shot("controls-panel-knob-ux-closed")
    check("nothing else was sent", ha.take(), [])
    return failures


if __name__ == "__main__":
    sys.exit(asyncio.run(main(run, lambda config: len(config["pages"]) == 3)))
