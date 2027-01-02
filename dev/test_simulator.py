"""Tests the simulator from the outside: web page API, touch, knob, tests, UI library and Home Assistant.

It plays the part of Home Assistant through ESPHome's native API, turns the knob with the arrow keys, touches
the window with the mouse, and checks which actions arrive. Needs Linux with Xvfb, xdotool and ImageMagick.

    esphome compile dev/simulator.yaml
    python dev/test_simulator.py <path of the compiled program> [folder for screenshots]
"""

import asyncio
import json
import math
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import urllib.error
import urllib.request

from aioesphomeapi import APIClient

DISPLAY = ":97"
WEB = "http://localhost:8097"
ENV = {**os.environ, "DISPLAY": DISPLAY, "KNOB_REMOTE_PORT": "8097"}
SD_CARD = tempfile.mkdtemp(prefix="knobremote-sd-")  # the folder that is the SD card of the simulator
ENV["KNOB_REMOTE_SD"] = SD_CARD
LIGHT, FAN, SCRIPT = "light.bedroom", "switch.fan", "script.movie_mode"


def control(id, type, name, icon, angle=None, width=100, **rest):
    layout = {"type": "center"} if angle is None else {"type": "border", "angle": angle, "width": width}
    return {"id": id, "type": type, "name": name, "icon": icon, "hue": None, "layout": layout, **rest}


def slider(id, name, angle, entity, prop, low, high, step, unit, immediate=True):
    return control(id, "slider", name, "thermometer" if prop == "color_temp" else "brightness-6", angle, entity=entity,
                   property=prop, min=low, max=high, step=step, unit=unit, immediate=immediate)


def settings(ux="normal", fan=FAN):
    run = lambda entity, name="", **data: {"entity": entity, "name": name, "data": data}
    return {
        "version": 1,
        "system": {"ux": ux, "brightness": 80, "screen_timeout": 0, "vibration": True},
        "theme": {"hue": 210},
        "pages": [
            {"id": "p1", "name": "臥室燈", "hue": 45, "info_control": None, "panels": [{"id": "n1", "name": "Panel 1", "controls": [
                slider("c1", "亮度", 0, LIGHT, "brightness", 0, 100, 5, "%"),
                control("c2", "switch", "", "lightbulb", entity=LIGHT),
                slider("c3", "色溫", 260, LIGHT, "color_temp", 2200, 6500, 100, "K", immediate=False),
                {**control("c4", "button", "電影模式", "movie-open", 100, action=run(SCRIPT)), "hue": 280},
            ]}]},
            {"id": "p2", "name": "遙控器", "hue": 200, "info_control": None, "panels": [{"id": "n2", "name": "Panel 1", "controls": [
                control("c5", "plus_minus", "音量", "speaker", up=run("remote.tv", "remote.send_command", command="up"),
                        down=run("remote.tv", "remote.send_command", command="down")),
                control("c6", "switch", "風扇", "fan", 0, 60, entity=fan),
            ]}, {"id": "n3", "name": "Panel 2", "controls": [control("c7", "button", "小夜燈", "lightbulb-night", action=run(SCRIPT))]}]},
        ],
    }


class FakeHomeAssistant:
    def __init__(self):
        self.states = {
            (LIGHT, ""): "on", (LIGHT, "brightness"): "128", (LIGHT, "color_temp_kelvin"): "4000", (LIGHT, "friendly_name"): "床頭燈",
            (FAN, ""): "off", ("switch.heater", ""): "on",
        }
        self.calls = []
        self.subscribed = []
        self.forecast = ""

    async def connect(self):
        self.client = APIClient("127.0.0.1", 6053, None)
        await self.client.connect(login=True)
        self.client.subscribe_states(lambda state: None)
        self.client.subscribe_home_assistant_states_and_services(
            on_state=lambda state: None, on_service_call=self.on_call, on_state_sub=self.on_subscribe, on_state_request=self.on_subscribe)

    def on_subscribe(self, entity, attribute):
        self.subscribed.append((entity, attribute or ""))
        self.send(entity, attribute or "")

    def send(self, entity, attribute=""):
        if (entity, attribute) in self.states:
            self.client.send_home_assistant_state(entity, attribute, self.states[entity, attribute])

    def on_call(self, call):
        data = {**call.data, **call.data_template}
        entity = data.pop("entity_id", None)
        self.calls.append((call.service, entity, data))
        if call.wants_response:
            self.client.send_homeassistant_action_response(call.call_id, True, response_data=json.dumps({"response": self.forecast}).encode())
        if call.service.startswith("homeassistant.turn_"):
            self.states[entity, ""] = call.service.removeprefix("homeassistant.turn_")
        if "brightness_pct" in data:
            self.states[entity, "brightness"] = str(round(float(data["brightness_pct"]) * 2.55))
            self.send(entity, "brightness")
        self.send(entity)

    def take(self):
        calls, self.calls = self.calls, []
        return calls


def do(*args):
    subprocess.run(["xdotool", *map(str, args)], env=ENV, check=True)


async def turn(steps, gap=0.03):
    for _ in range(abs(steps)):
        do("key", "Right" if steps > 0 else "Left")
        await asyncio.sleep(gap)


async def press(x, y):
    do("mousemove", x, y, "mousedown", 1)


async def release():
    do("mouseup", 1)
    await asyncio.sleep(0.1)


async def tap(x, y):
    await press(x, y)
    await asyncio.sleep(0.12)
    await release()


async def swipe(dx, dy, hold=0.0):
    # In one command, because the speed tells a swipe from a drag, and starting xdotool takes a while on a busy computer
    path = [("mousemove", 180 + dx * i // 5, 180 + dy * i // 5, "sleep", 0.02) for i in range(1, 6)]
    start = ("mousemove", 180, 180, "mousedown", 1, "sleep", 0.05 + hold)
    await asyncio.to_thread(do, *start, *(part for step in path for part in step))


async def flick(dx, dy):
    """A quick swipe. The finger leaves while it still moves."""
    path = [("mousemove", 180 + dx * i // 5, 180 + dy * i // 5, "sleep", 0.02) for i in range(1, 6)]
    await asyncio.to_thread(do, "mousemove", 180, 180, "mousedown", 1, "sleep", 0.05, *(part for step in path for part in step), "mouseup", 1)
    await asyncio.sleep(0.1)


async def drag(*points, rest=0.0):
    """Move the finger from point to point, about as fast as a slow hand. It stays on the screen."""
    for (x0, y0), (x1, y1) in zip(points, points[1:]):
        if (x0, y0) == points[0]:
            await press(x0, y0)
            await asyncio.sleep(0.05)  # so that the device sees where it landed
        for i in range(1, 11):
            do("mousemove", x0 + (x1 - x0) * i // 10, y0 + (y1 - y0) * i // 10)
            await asyncio.sleep(0.02)
    await asyncio.sleep(rest)


def ring(angle, radius=146):
    return round(180 + radius * math.sin(math.radians(angle))), round(180 - radius * math.cos(math.radians(angle)))


async def web(path, body=None):
    def request():
        data = None if body is None else (body if isinstance(body, bytes) else json.dumps(body).encode())
        try:
            with urllib.request.urlopen(urllib.request.Request(WEB + path, data, {"Content-Type": "application/json"}), timeout=5) as answer:
                return answer.status, answer.read()
        except urllib.error.HTTPError as error:
            return error.code, error.read()

    return await asyncio.to_thread(request)


async def run(program, shots):
    failures = []

    def check(name, got, want):
        ok = got == want
        print("ok  " if ok else "FAIL", name, "" if ok else f"\n     got  {got}\n     want {want}", flush=True)
        if not ok:
            failures.append(name)

    async def shot(name):
        if shots:
            await asyncio.sleep(0.12)
            subprocess.run(["import", "-window", "root", "-crop", "360x360+0+0", "+repage", str(shots / f"{name}.png")], env=ENV, check=True)

    async def settle(seconds=0.35):
        await asyncio.sleep(seconds)

    brightness = lambda calls: [c[2].get("brightness_pct") for c in calls if c[0] == "light.turn_on"]
    ha = FakeHomeAssistant()

    # ---- First start, settings and errors
    await shot("not-configured-offline")
    await ha.connect()
    await settle(0.6)
    await shot("not-configured")
    await ha.client.disconnect()
    await settle(0.6)
    await shot("not-configured-disconnected")
    check("the page is served", (await web("/"))[0], 200)
    check("no settings at first", json.loads((await web("/api/config"))[1])["pages"], [])
    broken = settings()
    broken["pages"][0]["panels"][0]["controls"][0]["entity"] = "switch.wrong"
    broken["pages"][0]["panels"][0]["controls"][3]["action"]["entity"] = ""
    status, body = await web("/api/config", broken)
    check("bad settings are refused", (status, json.loads(body)), (422, {"errors": [
        {"where": "c1", "code": "entity_type"}, {"where": "c4", "code": "action_missing"}]}))
    check("text that is not JSON is refused", (await web("/api/config", b"{oops"))[0], 422)
    check("nothing was saved", json.loads((await web("/api/config"))[1])["pages"], [])
    check("good settings are applied", (await web("/api/config", settings()))[0], 200)
    await shot("offline-home")
    await tap(180, 180)
    await shot("offline-panel")
    await tap(180, 180)
    await tap(*ring(180))

    # ---- Home Assistant connects
    await ha.connect()
    await settle(0.6)
    check("subscriptions", sorted(set(ha.subscribed)), sorted([
        (LIGHT, ""), (LIGHT, "brightness"), (LIGHT, "color_temp_kelvin"), (LIGHT, "friendly_name"), (FAN, "")]))
    await shot("home-light")

    # ---- Home: hold and turn, then change the page
    await press(180, 180)
    await settle(0.6)
    await shot("slider-hold")
    await turn(2)
    await settle()
    check("hold and turn on Home changes the brightness", brightness(ha.calls)[-1:], ["60"])
    ha.take()
    await release()
    await turn(1)
    await settle()
    check("turning on Home sends nothing", ha.take(), [])
    await shot("home-remote")
    await turn(-1)

    # ---- Panel, Normal UX
    await tap(180, 180)
    await settle()
    await shot("panel-light")
    await turn(1)
    await settle()
    await shot("slider-turn")
    check("turning on a panel changes the main control", brightness(ha.take())[-1:], ["65"])
    await settle(2.1)
    await tap(180, 180)
    await shot("switch-off")
    await settle(0.8)
    check("tap a switch", ha.take(), [("homeassistant.turn_off", LIGHT, {})])
    await shot("panel-light-off")
    await tap(180, 180)
    await shot("switch-on")
    await settle(0.8)
    check("tap it again", ha.take(), [("homeassistant.turn_on", LIGHT, {})])

    await press(180, 180)
    await settle(0.6)
    await turn(-1)
    await settle()
    check("a held switch waits", ha.take(), [])
    await release()
    await settle()
    check("and is sent on release", ha.take(), [("homeassistant.turn_off", LIGHT, {})])
    await press(180, 180)
    await settle(0.6)
    await release()
    check("hold without turning changes nothing", ha.take(), [])

    await tap(*ring(260))
    await turn(3)
    await settle()
    await shot("slider-apply")
    check("without Immediately-Apply nothing is sent yet", ha.take(), [])
    await tap(180, 292)
    await settle()
    check("Back sends nothing", ha.take(), [])
    await tap(*ring(260))
    await turn(3)
    await tap(180, 202)
    await settle()
    check("Apply sends the value", ha.take(), [("light.turn_on", LIGHT, {"color_temp_kelvin": "4300"})])

    await tap(*ring(100))
    await asyncio.sleep(0.2)
    await shot("button-trigger")
    await tap(*ring(100))
    await settle(0.9)
    check("tap a button twice, also during the flash", ha.take(), [("script.turn_on", SCRIPT, {})] * 2)
    await press(*ring(100))
    await settle(0.6)
    await shot("button-hold")
    await turn(3)
    await settle()
    await release()
    check("a held button runs once", ha.take(), [("script.turn_on", SCRIPT, {})])

    # ---- Fast turn: few messages, right end value
    await turn(-13, 0)
    await settle(0.5)
    sent = brightness(ha.take())
    check("a fast turn ends at the right value", sent[-1:], ["0"])
    check("and is not sent for every step", len(sent) < 10, True)
    await settle(2.1)

    # ---- Swipes, second page and second panel
    await flick(0, -100)
    await settle()

    # The screen follows the finger
    await drag((280, 180), (200, 180), rest=0.3)
    await shot("drag-home")
    await release()
    await settle()
    await shot("drag-home-back")  # it was not half way
    await drag((200, 180), (320, 180), rest=0.3)
    await shot("drag-home-end")  # there is no page before the first
    await release()
    await drag((340, 180), (60, 180), rest=0.3)
    await release()
    await settle()
    await shot("drag-home-next")
    await drag((60, 180), (340, 180), (60, 180), (340, 180), rest=0.3)
    await release()
    await drag((180, 60), (180, 180), rest=0.3)
    await shot("drag-shade")
    await drag((180, 180), (180, 260), rest=0.3)
    await release()
    await settle()
    await drag((220, 180), (150, 180), rest=0.3)
    await shot("drag-shade-items")
    await drag((150, 180), (110, 180), rest=0.3)
    await release()
    await settle()
    await shot("drag-shade-next")
    await drag((180, 300), (180, 240), rest=0.3)
    await shot("drag-shade-up")
    await release()
    await settle()
    await shot("drag-shade-stays")
    await drag((180, 300), (180, 100), rest=0.3)
    await release()
    await settle()
    await shot("drag-shade-closed")
    check("moving around sends nothing", ha.take(), [])
    await flick(-100, 0)
    await tap(180, 180)
    await shot("panel-remote")
    await turn(1)
    await shot("plus-minus-increase")
    await turn(-2)
    await settle()
    command = lambda c: ("remote.send_command", "remote.tv", {"command": c})
    check("plus / minus", ha.take(), [command("up"), command("down"), command("down")])
    await settle(2.1)
    await flick(-100, 0)
    await settle()
    await shot("panel-2")
    await drag((100, 180), (220, 180), rest=0.3)
    await shot("drag-panel")
    await release()
    await settle()
    await turn(4)
    await settle(0.8)
    check("one continuous turn runs a button once", ha.take(), [("script.turn_on", SCRIPT, {})])
    await turn(1)
    await settle(0.8)
    check("a new turn runs it again", ha.take(), [("script.turn_on", SCRIPT, {})])
    await tap(*ring(180))

    # ---- New entity while Home Assistant stays connected, and Knob UX
    ha.subscribed.clear()
    check("new settings are applied", (await web("/api/config", settings("knob", "switch.heater")))[0], 200)
    await settle(0.5)
    check("only the new entity is announced, without a reconnect", ha.subscribed, [("switch.heater", "")])
    await turn(-1)
    await tap(300, 300)  # any position enters the page
    await settle()
    await shot("panel-knob-ux")
    await swipe(80, 0, hold=0.6)
    await settle(0.2)
    await shot("panel-knob-ux-dragging")  # the finger is still down, and nothing covers the panel
    await release()
    await settle()
    await shot("panel-knob-ux-center")
    ha.take()
    await tap(60, 300)
    await settle(0.8)
    check("press-swipe moves to the next control, tap anywhere runs it", ha.take(), [("homeassistant.turn_on", LIGHT, {})])
    await press(80, 180)
    for i in range(1, 7):  # the finger moves slowly, from the moment it lands
        do("mousemove", 80 + 10 * i, 180)
        await asyncio.sleep(0.07)
    await release()
    await settle()
    await shot("panel-knob-ux-slow")
    ha.take()
    await turn(-2)
    await settle()
    await shot("panel-knob-ux-turned")
    check("turning only chooses another control", ha.take(), [])
    await turn(2)
    await tap(60, 300)  # opens it
    await turn(1)
    await settle()
    check("press-swipe without waiting first", ha.take(), [])  # the colour temperature waits for Apply
    await shot("slider-apply-knob-ux")
    await flick(0, 100)
    await settle()
    await shot("shade-over-slider")
    check("the shade opens and nothing is applied", ha.take(), [])
    await flick(0, -100)
    await flick(0, -100)  # a quick swipe still leaves the panel
    await settle()
    await shot("home-knob-ux")

    # ---- Pull-down shade: it controls the device itself
    async def brightness_of_screen():
        return json.loads((await web("/api/config"))[1])["system"]["brightness"]

    await flick(0, 100)
    await settle()
    await shot("shade-brightness")
    await tap(180, 180)
    await settle()
    await turn(-2)
    await settle()
    await shot("shade-brightness-set")
    await tap(180, 180)
    await settle()
    check("the brightness is saved, with steps as wide as those of the knob", await brightness_of_screen(), 72)
    await turn(1)
    await settle(0.5)
    await shot("shade-countdown")
    await tap(180, 180)
    await settle()
    await turn(5)
    await settle()
    await shot("countdown-set")
    await tap(180, 180)
    await settle(1.2)
    await shot("countdown-running")
    await tap(180, 180)
    await settle()
    await shot("countdown-paused")
    await flick(0, -100)
    await settle()
    await shot("shade-countdown-paused")
    await flick(0, -100)
    await settle()
    await shot("after-shade")
    check("the shade sends nothing to Home Assistant", ha.take(), [])

    # ---- Tests: started and stopped from the web page. Input is only shown there and on the device
    async def state():
        await settle()
        return json.loads((await web("/api/test"))[1])

    check("no test runs without a page", await state(), {"active": False})
    await web("/api/test", b"reset")
    check("a command alone starts nothing", await state(), {"active": False})
    await web("/api/test", b"start")
    first = await state()
    check("a test starts", [event[2:4] for event in first["events"]], [["reset", ""]])
    tabs = ["knob", "touch", "display", "vibration", "speaker", "microphone", "lights", "battery", "sd_card"]
    check("it starts with the knob, and has every test", (first["tab"], first["tabs"]), ("knob", tabs))

    # ---- Knob, touch and vibration
    await turn(3)
    await turn(-1)
    await settle()
    await shot("test-knob")
    await web("/api/test", b"show touch")
    await shot("test-touch")
    await flick(80, 0)
    await tap(180, 180)
    await press(120, 250)
    await settle(0.7)
    await shot("test-hold")
    x, y = (await state())["touch"]
    check("the test shows where the finger is", abs(x - 120) <= 1 and abs(y - 250) <= 1, True)  # the driver rounds
    await release()
    await web("/api/test", b"vibrate_long")
    now = await state()
    check("the test counts steps", (now["position"], now["right"], now["left"]), (2, 3, 1))
    check("the finger is gone", "touch" in now, False)
    kinds = [(kind, detail) for _, _, kind, detail, _ in now["events"] if kind not in ("step", "touch")]
    check("the test shows gestures", kinds, [
        ("reset", ""), ("swipe", "right"), ("tap", ""), ("hold", ""), ("hold_release", ""), ("vibrate", "long")])

    # ---- Press-swipe, and an unknown command
    await press(180, 180)
    await settle(0.7)
    do("mousemove", 180, 80)
    await settle(0.1)
    await release()
    await web("/api/test", b"oops")
    kinds = [(kind, detail) for _, _, kind, detail, _ in (await state())["events"] if kind != "touch"]
    check("press-swipe", kinds[-3:], [("hold", ""), ("hold_release", ""), ("press_swipe", "up")])

    async def debug(**command):
        if command:
            await web("/api/debug", command)
            await settle()
        return json.loads((await web("/api/debug"))[1])

    # ---- The other tests
    await web("/api/test", b"show display")
    await web("/api/test", b"display speed knob")
    before = (await state())["display"]
    check("the screen test starts with the indicator", (before["pattern"], before["speed"]), ("indicator", "knob"))
    await turn(8)
    now = (await state())["display"]
    check("the knob moves the pattern", (now["place"] - before["place"]) % 1000 in range(266, 268), True)
    await shot("test-display-indicator")
    for pattern in ("bar_x", "bar_y", "checker", "lines", "gradient", "red"):
        await web("/api/test", f"display pattern {pattern}".encode())
        check(f"pattern {pattern}", (await state())["display"]["pattern"], pattern)
        await shot(f"test-display-{pattern}")
    await web("/api/test", b"display from_bottom 0")
    check("an option changes", (await state())["display"]["from_bottom"], False)
    await web("/api/test", b"display pattern indicator")
    await web("/api/test", b"display speed fast")
    first_place = (await state())["display"]["place"]
    check("the pattern moves by itself", (await state())["display"]["place"] != first_place, True)
    await web("/api/test", b"display limit 10")
    await web("/api/test", b"display brightness 40")
    await web("/api/test", b"display brightness 0")
    await debug(monitor={"fps": True})
    await settle(3.2)
    check("the pictures per second are limited", (await debug())["measured"]["pictures"] in range(8, 13), True)
    await debug(monitor={"fps": False})
    now = (await state())["display"]
    check("the test has nothing about the speed", {"fps", "pictures", "torn"} & now.keys(), set())
    check("the brightness changes, but not to nothing", now["brightness"], 40)
    await shot("test-display-fps")
    await web("/api/test", b"show vibration")
    await web("/api/test", b"vibrate_short")
    await shot("test-vibration")
    await web("/api/test", b"show speaker")
    await shot("test-speaker")
    check("the LEDs belong to their own test", "lights" in await state(), False)
    await web("/api/test", b"show microphone")
    now = await state()
    await shot("test-microphone")
    check("the microphones run", (now["tab"], now["microphone"]["state"]), ("microphone", "running"))
    await web("/api/test", b"show lights")
    await web("/api/test", b"lights green")
    check("all LEDs in one colour", (await state())["lights"]["mode"], "green")
    await shot("test-lights-green")
    await web("/api/test", b"lights one_by_one")
    await settle(0.6)
    check("one LED after the other", (await state())["lights"]["current"], 2)
    await shot("test-lights-one-by-one")
    await web("/api/test", b"show battery")
    idle = {"state": "battery", "mv": 3870, "percent": 60, "calibration": {"state": "idle", "end_mv": 3300}}
    check("the battery", (await state())["battery"], idle)
    await shot("test-battery")
    await web("/api/test", b"battery start")
    await settle(4)
    check("the calibration starts without USB", (await state())["battery"]["calibration"]["state"], "discharging")
    await shot("test-battery-calibration")
    for command in (b"show knob", b"stop"):
        await web("/api/test", command)
    now = await state()
    check("nothing else ends the calibration", (now["active"], now["tab"], now["battery"]["calibration"]["state"]), (True, "battery", "discharging"))
    await web("/api/test", b"battery cancel")
    check("it can be cancelled", (await state())["battery"], idle)
    await web("/api/test", b"sd_card")
    await web("/api/test", b"show sd_card")
    check("the SD card is only tested in its own test", (await state())["sd_card"], {"state": "idle"})
    await shot("test-sd-card")
    await web("/api/test", b"sd_card")
    check("the SD card works", (await state())["sd_card"], {"state": "passed", "mb": 32000})
    check("its other files stay, and the test file goes", os.listdir(SD_CARD), ["photo.jpg"])
    await shot("test-sd-card-passed")
    os.rename(SD_CARD, SD_CARD + "-away")
    await web("/api/test", b"sd_card")
    check("a card that takes no file", (await state())["sd_card"], {"state": "failed", "error": "write", "mb": 32000})
    os.rename(SD_CARD + "-away", SD_CARD)
    await shot("test-sd-card-failed")
    await web("/api/test", b"show lights")
    await web("/api/test", b"show nothing")
    check("an unknown test changes nothing", (await state())["tab"], "lights")
    await web("/api/test", b"show knob")
    now = await state()
    check("back to the knob", (now["tab"], now["position"], "microphone" in now, "lights" in now), ("knob", 10, False, False))

    # ---- Count again
    await web("/api/test", b"reset")
    now = await state()
    check("counting starts again", (now["position"], now["right"], now["left"]), (0, 0, 0))

    # ---- A full log is more than the 5 KB that ESPHome's own JSON functions can send
    for _ in range(160):
        await web("/api/test", b"vibrate_long")
    check("a full log arrives", len((await state())["events"]), 150)
    # ---- The test ends, and leaves nothing behind
    await web("/api/test", b"show display")
    await web("/api/test", b"stop")
    check("the test ends", await state(), {"active": False})
    await shot("after-test")
    await web("/api/test", b"start")
    check("and starts again with the knob", (await state())["tab"], "knob")
    await settle(11)
    check("without a page it ends by itself", await state(), {"active": False})
    check("the test sends nothing to Home Assistant", ha.take(), [])

    # ---- UI library: every part, and what it reports
    async def library(**values):
        if values:
            await web("/api/library", values)
        await settle(0.25)
        return json.loads((await web("/api/library"))[1])

    def kinds_after(now, last):
        return [(kind, detail, value) for id, _, kind, detail, value in now["events"] if id > last]

    check("the preview is closed at the start", (await library())["active"], False)
    await web("/api/test", b"start")
    await web("/api/test", b"show display")
    await web("/api/test", b"display brightness 40")
    now = await library(active=True, ring="level", middle="value", button="text", level=90, hue=45, text="亮度")
    check("the preview opens", (now["active"], now["level"], now["screen"]["width"]), (True, 90, 360))
    await turn(3)
    now = await library()
    check("the test of the screen ends, with its brightness", (await state(), now["brightness"]), ({"active": False}, 72))
    check("the brightness changes, but not to nothing", [(await library(brightness=value))["brightness"] for value in (25, 0, 30)], [25, 1, 30])
    now = await library()
    check("the knob changes the level up to its end", (now["level"], kinds_after(now, 0)), (100, [
        ("turn", "right", 1), ("turn", "right", 1), ("turn", "right", 1), ("limit", "right", 0)]))
    await shot("library-level")
    await tap(180, 326)
    await settle(1.3)
    now = await library()
    check("the button closes it, and it opens again", (now["events"][-1][2:4], now["level"]), (["tap", "button"], 100))
    last = (await library(check=True, level=50))["events"][-1][0]
    await turn(-1)
    await settle()
    await shot("library-check")
    await tap(180, 180)
    check("a tap in the middle applies", kinds_after(await library(), last), [
        ("turn", "left", 1), ("tap", "middle", 0), ("apply", "", 45)])
    for name, values in {
        "temperature": {"ring": "spectrum", "middle": "value", "button": "text", "text": "色溫"},
        "plus-minus": {"ring": "spin_direction", "middle": "plus_minus", "button": "text", "icon": "brightness-6"},
        "button": {"ring": "trigger", "middle": "icon", "button": "none", "icon": "movie-open", "hue": 280},
        "switch": {"ring": "trigger", "middle": "switch", "button": "none", "icon": "lightbulb", "hue": 45},
        "countdown": {"ring": "progress", "middle": "value", "button": "icon", "level": 100, "on": False, "hue": 200},
        "alert": {"ring": "alert", "middle": "status", "button": "none", "icon": "bell-ring", "hue": 0},
        "waiting": {"ring": "waiting", "middle": "status", "button": "none", "icon": "wifi-sync", "hue": 210},
        "rotation": {"ring": "rotation", "middle": "reading", "button": "none", "text": "旋鈕"},
        "battery": {"ring": "progress_whole", "middle": "reading", "button": "none", "level": 60},
        "meters": {"ring": "meters", "middle": "reading", "button": "none", "level": 60},
        "lights": {"ring": "lights", "middle": "reading", "button": "none"},
        "page": {"ring": "page", "middle": "none", "button": "text"},
        "color": {"ring": "hues", "middle": "color", "button": "text", "level": 60, "text": "燈光顏色"},
        "options": {"ring": "page", "middle": "options", "button": "text"},
        "options-many": {"ring": "page", "middle": "options_many", "button": "text"},
        "date": {"ring": "ticks", "middle": "date", "button": "text", "hue": 145, "text": "日期"},
        "time": {"ring": "ticks", "middle": "time", "button": "text", "text": "時間"},
        "datetime": {"ring": "ticks", "middle": "datetime", "button": "text", "text": "日期時間"},
    }.items():
        now = await library(check=False, view="overlay", **values)
        check(f"library: {name}", {key: now[key] for key in values}, values)
        await web("/api/library", {"do": "turn_right"})
        if name == "countdown":
            await web("/api/library", {"do": "tap_button"})
            await settle(2.3)
            now = await library()
            check("the time runs", (now["on"], now["level"] < 100), (True, True))
        if name == "meters":
            check("the knob changes the meters", (await library())["level"], 65)
        if name == "switch":
            check("the knob switches it on", (await library())["on"], True)
        await shot(f"library-{name}")
    for style in ("thin", "none", "thick"):
        theme = {"overlay_lines": style, "panel_lines": style, "middle": {"thin": "fixed", "none": "black", "thick": "by_value"}[style]}
        for view in ("overlay", "few", "many", "colors", "center"):
            now = await library(theme=theme, view=view, ring="level", middle="value", button="text")
            check(f"style {style}, {view}", (now["theme"], now["view"]), (theme, view))
            await shot(f"library-{style}-{view}")
    last = now["events"][-1][0]
    await tap(180, 180)
    await tap(180, 326)
    now = await library()
    check("a panel tells which control was tapped", kinds_after(now, last), [("tap", "item", 0), ("tap", "button", 0)])
    check("the button of a panel shows the next one", now["view"], "few")
    last = (await library(ux="knob"))["events"][-1][0]
    await turn(2)
    await shot("library-panel-knob-ux")
    await tap(180, 40)
    check("in Knob UX, a tap anywhere is for the current control", kinds_after(await library(), last)[-1], ("tap", "item", 2))
    await library(ux="normal")
    await turn(-4)
    await shot("library-panel-normal-ux")
    await web("/api/library", b"oops")
    now = await library(ring="nothing", icon="nothing", hue=999, level=-5)
    check("unknown values change nothing", (now["ring"], now["icon"], now["hue"], now["level"]), ("level", "wifi-sync", 360, 0))
    await library(theme={"overlay_lines": "thin", "panel_lines": "thin", "middle": "black"})

    # Choices that a tap applies
    last = (await library(view="overlay", ring="ticks", middle="date", button="text", check=True, hue=145, text="日期"))["events"][-1][0]
    await tap(262, 172)  # the day
    await turn(1)
    await turn(-1)
    await settle()
    await shot("library-date-day")
    await tap(180, 240)
    check("a tap on a number selects it, one below applies", kinds_after(await library(), last), [
        ("tap", "field", 2), ("turn", "right", 1), ("limit", "right", 0), ("turn", "left", 1), ("tap", "middle", 0), ("apply", "", -1)])
    last = (await library(middle="time", check=False))["events"][-1][0]
    await turn(-12)  # past 0
    await settle()
    await shot("library-time-start-again")
    check("the hours start again", [event for event in kinds_after(await library(), last) if event[0] == "limit"], [])
    last = (await library(middle="date"))["events"][-1][0]
    await tap(90, 172)  # the year
    await turn(20)
    await settle()
    await shot("library-date-year")
    check("the years go on", [event for event in kinds_after(await library(), last) if event[0] in ("tap", "limit")], [("tap", "field", 0)])
    await debug(monitor={"fps": True, "chart": True, "cpu": True}, record=2, redraw=True)
    await library(do="enter")
    await turn(1)
    await settle(2.2)
    check("the debug menu records the preview too", (await debug())["recording"], "done")
    kinds = {row[0] for row in json.loads((await web("/api/debug/recording"))[1])["rows"]}
    check("with its content and what it received", kinds >= {"view", "ring", "middle", "picture", "turn"}, True)
    await shot("library-monitor")
    before = (await library())["screen"]["picture"]
    await asyncio.sleep(1)
    check("the screen is drawn all the time", (await library())["screen"]["picture"] - before > 20, True)
    await debug(redraw=False)
    await settle(3.2)
    check("without it, only the blinking arrows are drawn", 0 < (await debug())["measured"]["pictures"] <= 4, True)
    await shot("library-monitor-blinking")
    await library(view="few")
    await settle(3.2)
    check("without it, nothing is drawn while nothing changes", (await debug())["measured"]["pictures"], 0)
    await shot("library-monitor-resting")
    await debug(monitor={"fps": False})
    await library(view="overlay")
    await shot("library-monitor-off")
    before = (await library())["screen"]["picture"]
    await asyncio.sleep(1)
    check("then only when something changes", (await library())["screen"]["picture"] - before < 5, True)
    # Two pictures take turns. Each must have what was drawn into the other one.
    for view in ("overlay", "many", "weather"):
        await library(view=view, ring="level", middle="value", level=50)
        await settle()
        for steps in (1, 1, -1, 1):
            await turn(steps)
            await asyncio.sleep(0.05)
        await settle(1)
        parts = (await web("/api/screen"))[1]
        await debug(monitor={"fps": True})
        await debug(monitor={"fps": False})
        await settle(0.5)
        check(f"drawn in parts, {view} looks as drawn at once", parts == (await web("/api/screen"))[1], True)
    await library(view="overlay")
    last = (await library(ring="page", middle="options", check=True))["events"][-1][0]
    await turn(-1)
    await turn(-1)
    await settle()
    await shot("library-options-first")
    check("the options have an end", kinds_after(await library(check=False), last)[-1], ("limit", "left", 0))

    # Cards, Home and the shade
    for view in ("card", "card_text", "weather", "home", "shade"):
        now = await library(view=view, text="洗衣機", icon="water-percent", hue=200, level=45, on=False)
        check(f"library: {view}", now["view"], view)
        await settle(0.4)
        await shot(f"library-{view}")
    await library(on=True, level=15)
    await shot("library-shade-charging")
    last = now["events"][-1][0]
    await turn(1)
    await settle(0.4)
    await tap(180, 180)
    await settle()
    await shot("library-shade-sound")
    await tap(300, 180)
    await web("/api/library", {"do": "swipe_up"})
    now = await library()
    check("the shade reacts, and closes", (now["view"], kinds_after(now, last)), ("home", [
        ("turn", "right", 1), ("tap", "item", 1), ("tap", "right", 0), ("swipe", "up", 0)]))
    last = now["events"][-1][0]
    await turn(1)
    await settle(0.05)
    await shot("library-home-moving")
    await web("/api/library", {"do": "swipe_left"})
    await turn(1)
    await turn(1)
    await settle(0.4)
    await shot("library-home-last")
    await tap(180, 180)
    now = await library()
    check("Home goes from card to card up to its end", kinds_after(now, last)[-2:], [("limit", "right", 0), ("tap", "item", 3)])
    await web("/api/library", {"do": "swipe_down"})
    now = await library()
    check("Home opens the shade", now["view"], "shade")
    await tap(180, 340)
    check("a tap below closes the shade", (await library())["view"], "home")
    last = (await library(view="weather"))["events"][-1][0]
    await turn(1)
    await settle(0.4)
    await shot("library-weather-next")
    await tap(180, 180)
    await tap(180, 20)
    check("only a tap outside closes a card", kinds_after(await library(), last)[1:], [("tap", "middle", 0), ("tap", "outside", 0)])
    await settle(1.2)

    # The screen follows the finger. It goes on when the finger was half way, and otherwise back.
    async def dragged(name, *points):
        last = (await library())["events"][-1][0]
        await drag(*points, rest=0.3)
        await shot(f"library-drag-{name}")
        await release()
        now = await library()
        await settle(0.3)
        await shot(f"library-drag-{name}-end")
        return now["view"], [event[1:] for event in kinds_after(now, last) if event[0] == "drag"], kinds_after(now, last)

    await library(view="home")
    check("a short way goes back", (await dragged("home-back", (280, 180), (200, 180)))[:2], ("home", [("left", 0)]))
    check("Home goes on", (await dragged("home", (320, 180), (70, 180)))[:2], ("home", [("left", 1)]))
    await tap(180, 180)
    check("it is the second card", (await library())["events"][-1][2:], ["tap", "item", 1])
    check("the shade needs half of its way", (await dragged("shade-back", (180, 60), (180, 160)))[:2], ("home", [("down", 0)]))
    check("the shade opens", (await dragged("shade", (180, 60), (180, 260)))[:2], ("shade", [("down", 1)]))
    check("the items of the shade", (await dragged("shade-items", (100, 180), (210, 180)))[:2], ("shade", [("right", 1)]))
    check("the shade closes", (await dragged("shade-up", (180, 300), (180, 100)))[:2], ("home", [("up", 1)]))
    await library(view="weather")
    check("the weather", (await dragged("weather", (320, 180), (70, 180)))[:2], ("weather", [("left", 1)]))
    await library(view="few")
    check("the first panel has none before it", (await dragged("panel-limit", (70, 180), (320, 180))), ("few", [("right", 1)], [
        ("drag", "right", 1), ("limit", "left", 0)]))
    check("the next panel", (await dragged("panel", (320, 180), (70, 180)))[:2], ("many", [("left", 1)]))
    await library(view="few", ux="knob")
    view, _, events = await dragged("panel-knob-ux", (160, 180), (200, 180))
    check("in Knob UX, a slow finger moves the frame", (view, events), ("few", [("press_swipe", "right", 0)]))
    await library(ux="normal", view="overlay", ring="page", middle="options", check=False)
    check("Select", (await dragged("options", (180, 220), (180, 150)))[1], [("up", 1)])
    now = await library(active=False)
    check("the preview closes, and the brightness comes back", (now["active"], now["brightness"]), (False, 72))
    await shot("after-library")
    await web("/api/test", b"start")
    await library(active=True)
    check("the preview ends a test", await state(), {"active": False})
    await web("/api/test", b"start")
    check("and a test ends the preview", ((await library())["active"], (await state())["active"]), (False, True))
    await web("/api/test", b"stop")
    check("the preview sends nothing to Home Assistant", ha.take(), [])

    # ---- Home Assistant disconnects
    await ha.client.disconnect()
    await settle(1.3)
    check("status says disconnected", json.loads((await web("/api/status"))[1])["connected"], False)
    return failures


def start(program, folder):
    return subprocess.Popen([program], env={**ENV, "KNOB_REMOTE_CONFIG": f"{folder}/config.json", "ESPHOME_PREFDIR": folder},
                            stdout=open(f"{folder}/log.txt", "a"), stderr=subprocess.STDOUT)


async def wait_until_ready():
    for _ in range(100):
        try:
            await web("/api/status")
            break
        except urllib.error.URLError:
            await asyncio.sleep(0.1)
    await asyncio.sleep(0.5)  # for the first screen


async def main(run, after_restart):
    """Runs the simulator with nothing saved, and then `run`. `after_restart` gets the settings that are left, and tells
    whether they are right."""
    program = str(Path(sys.argv[1]).resolve())
    shots = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else None
    if shots:
        shots.mkdir(parents=True, exist_ok=True)
    screen = subprocess.Popen(["Xvfb", DISPLAY, "-screen", "0", "360x360x24"], stderr=subprocess.DEVNULL)
    with tempfile.TemporaryDirectory() as folder:
        await asyncio.sleep(1)
        device = start(program, folder)
        try:
            await wait_until_ready()
            Path(SD_CARD, "photo.jpg").touch()
            failures = await run(program, shots)
            # ---- The settings are still there after a restart
            device.terminate()
            device.wait()
            device = start(program, folder)
            await wait_until_ready()
            if not after_restart(json.loads((await web("/api/config"))[1])):
                failures.append("settings after a restart")
        finally:
            device.kill()
            screen.terminate()
            shutil.rmtree(SD_CARD, ignore_errors=True)
            if shots:
                (shots / "log.txt").write_text(Path(f"{folder}/log.txt").read_text())
    print(f"{len(failures)} failed" if failures else "All passed")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(asyncio.run(main(run, lambda config: len(config["pages"]) == 2)))
